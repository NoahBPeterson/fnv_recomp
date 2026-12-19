#include "fnv_native_animation.h"
#include "fnv_idle_record.h"

// 0x005fe810. Keep ANAM as two 32-bit IDs until all files have registered
// their forms. A pending ID is never a C++ pointer, even on Win32.
bool TESIdleForm::LoadForm(TESFile* file)
{
    if (!file || file->GetTESForm() != 0x48)
        return false;
    LoadRecordHeader(file);
    SetInitializationState(false);
    if (file->IsCurrentFormCompressed() && !file->GetDecompressedBuffer())
        return false;
    bool hasLinks = false;
    FnvTES::IdleRecord::Links links{};
    for (unsigned tag = file->GetChunkID(); tag; tag = file->GetChunkID())
    {
        const unsigned size = file->GetChunkSize();
        unsigned char block[8]{};
        switch (tag)
        {
        case 0x44494445: { // EDID
            char text[512]{};
            if (size >= sizeof text || !file->GetChunkData(text, 0))
                return false;
            SetEditorID_AtRuntime(text);
            break;
        }
        case 0x444e424f: readOBNDSubRecord(file); break;
        case 0x4c444f4d:
        case 0x54444f4d: TESModel::LoadModelData(this, file); break;
        case 0x41544144: // DATA
            if (size > sizeof block || !file->GetChunkData(block, 0) ||
                !FnvTES::IdleRecord::DecodeData(block, size, file->IsEndianConversionRequired(), data))
                return false;
            break;
        case 0x41445443: Conditions.Load(file); break;
        case 0x4d414e41: // ANAM
            if (size != sizeof block || !file->GetChunkData(block, 0) ||
                !FnvTES::IdleRecord::DecodeLinks(block, size, file->IsEndianConversionRequired(), links))
                return false;
            hasLinks = true;
            break;
        }
        if (!file->NextChunk())
            break;
    }
    pendingLinks = links;
    pParentIdle = pPrevIdle = nullptr;
    if (hasLinks)
        FnvStartup::AddLoadedIdle(this);
    return true;
}

// Resolve the actual TESIdleForm, never a model, impact dataset or ANIO.
void TESIdleForm::InitItem()
{
    if (static_cast<const TESForm&>(*this).GetInitialized())
        return;
    Conditions.InitItem(this);
    const unsigned section = data.m_ucAnimationGroupSection & 0x3f;
    if (section >= 8 && section != 20 && section != 21)
    {
        Warning("Invalid animation group section on idle %08X; using special idle", iFormID);
        data.m_ucAnimationGroupSection = (data.m_ucAnimationGroupSection & 0xc0) | 7;
    }
    auto* file = GetFile(-1);
    const auto resolve = [&](unsigned id) -> TESIdleForm* {
        if (!id)
            return nullptr;
        TESForm::RemapFormIDForFile(id, file);
        auto* form = dynamic_cast<TESIdleForm*>(TESForm::GetFormByID(id));
        if (!form || form == this)
        {
            Warning("Invalid idle link %08X on idle %08X", id, iFormID);
            return nullptr;
        }
        return form;
    };
    pParentIdle = resolve(pendingLinks.parent);
    pPrevIdle = resolve(pendingLinks.previous);
    pendingLinks = {};
    SetInitializationState(true);
}

bool TESIdleForm::IsFlag40Set() { return (data.m_ucAnimationGroupSection & 0x40) != 0; }
bool TESIdleForm::TESIdleForm_GetAllowNoFile() { return (data.m_ucAnimationGroupSection & 0x80) != 0; }
unsigned TESIdleForm::GetChildCount() { return pChildIdles ? pChildIdles->GetSize() : 0; }
TESIdleForm* TESIdleForm::GetChildByIndex(unsigned index)
{
    return pChildIdles ? dynamic_cast<TESIdleForm*>(pChildIdles->GetFormAt(index)) : nullptr;
}

void TESIdleForm::UnregisterIdleForm()
{
    const bool loose = IsFlag40Set();
    auto* array = (!loose && pParentIdle) ? pParentIdle->pChildIdles : FnvStartup::GetIdleForms(this, loose, false);
    if (!array)
        return;
    const auto index = array->GetIndexOfForm(this);
    if (index == ~0u)
        return;
    array->RemoveAt(index);
    array->Compact();
    if (loose)
        data.m_ucAnimationGroupSection &= ~0x40;
    else
    {
        pParentIdle = nullptr;
        if (auto* next = dynamic_cast<TESIdleForm*>(array->GetFormAt(index)))
        {
            if (static_cast<const TESForm&>(*next).GetInitialized())
                next->pPrevIdle = pPrevIdle;
            else
                next->pendingLinks.previous = pPrevIdle ? pPrevIdle->iFormID : 0;
        }
        pPrevIdle = nullptr;
    }
}

// 0x005fefa0. Use native form pointers; the original helpers borrowing
// "SetSize(index, unsigned*)" and "GetDecalTextureSet" were folded bodies.
void TESIdleForm::FixNextIdles(NiFormArray* array)
{
    if (!array)
        return;
    auto* current = this;
    // A malformed previous-link cycle must not recurse indefinitely.
    for (unsigned remaining = array->GetSize(); remaining; --remaining)
    {
        auto index = array->GetIndexOfForm(current);
        if (index == ~0u)
            return;
        TESIdleForm* next = nullptr;
        unsigned nextIndex = 0;
        for (unsigned i = 0; i < array->GetSize(); ++i)
        {
            auto* form = dynamic_cast<TESIdleForm*>(array->GetFormAt(i));
            if (form && form != current && form->pPrevIdle == current)
            {
                if (next)
                {
                    Warning("Multiple next idles for %08X", current->iFormID);
                    break;
                }
                next = form;
                nextIndex = i;
            }
        }
        if (!next || nextIndex == index + 1)
            return;
        array->RemoveAt(nextIndex);
        array->Compact();
        index = array->GetIndexOfForm(current);
        array->SetFormAtIndex(index + 1, next);
        array->Compact();
        current = next;
    }
}
