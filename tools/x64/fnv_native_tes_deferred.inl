// PC 00550340, 00550500 and 00550f60. Included after fnv_native_tes_cell.inl.
#include "fnv_cell_groups.h"
#include "TES_RETURN_CODE.h"
#include <mutex>

extern TESObjectCELL* DAT_011c3f30;
int __cdecl FindFormEnumIndex(unsigned);
char __cdecl TESObjectCELL_GetLoadingTempData();
void __cdecl TESObjectCELL_SetLoadingTempData(bool);

namespace {
struct ScopedTempLoad
{
    TESDataHandler& handler;
    TESObjectCELL* previousCell;
    bool previousReading, previousTemp;
    ScopedCellLoadChanges changes;

    ScopedTempLoad(TESDataHandler& data, TESObjectCELL* cell)
        : handler(data), previousCell(DAT_011c3f30), previousReading(data.bSaveLoad),
          previousTemp(TESObjectCELL_GetLoadingTempData() != 0), changes(g_BGSSaveLoadGame)
    {
        DAT_011c3f30 = cell;
        handler.SetBoolAt61a(true);
        TESObjectCELL_SetLoadingTempData(true);
    }
    ~ScopedTempLoad()
    {
        TESObjectCELL_SetLoadingTempData(previousTemp);
        handler.SetBoolAt61a(previousReading);
        DAT_011c3f30 = previousCell;
    }
};

unsigned MapCellLabel(TESFile* file, unsigned id)
{
    TESForm::RemapFormIDForFile(id, file);
    return id;
}
}

void TESObjectCELL::TESObjectCELL_SetHasTempData(bool active)
{
    if (active)
        cCellFlags |= 0x10u;
    else
        cCellFlags &= static_cast<unsigned char>(~0x10u);
}

bool TESObjectCELL::LoadTempDataFromFile(TESFile* file)
{
    using namespace FnvTES;
    if (!file)
        return false;
    if (!file->IsMasterFile())
        return true;
    if (!g_dataHandler || !file->m_pFile)
        return false;
    const std::lock_guard<std::recursive_mutex> lock(CellReadLock());
    const ScopedTempLoad scope(*g_dataHandler, this);
    const bool overrideFile = !file->GetMasterList_00464df0()->IsEmpty();
    return CellGroups::WalkTemporary(*file->m_pFile, file->bMustEndianConvert, file->m_filesize,
        file->GetOffset(), GetFormID(), [file](unsigned id) { return MapCellLabel(file, id); },
        [file, overrideFile](const CellGroups::Record& record) {
            if (!CellGroups::ChildType(FindFormEnumIndex(record.header.form)))
                return false;
            const unsigned id = MapCellLabel(file, record.header.iFormID);
            if (!TESFile::GetTempIDCanLoadFromFile(id, file) || TESForm::GetFormByID(id) ||
                (overrideFile && (record.header.flags & 0x20u)))
                return true;
            if (auto* save = g_BGSSaveLoadGame)
                if (!save->GetSaveGameLoading() && save->ContainsReference(id))
                    return true;
            if (!file->SetOffset(record.offset) || file->GetFormID() != id ||
                (file->IsCurrentFormCompressed() && !file->GetDecompressedBuffer()))
                return false;
            return g_dataHandler->ConstructObject(file, false, nullptr, false);
        });
}

bool TESObjectCELL::LoadAllTempData()
{
    const std::lock_guard<std::recursive_mutex> lock(FnvTES::CellReadLock());
    if (GetHasTempData())
        return true;
    bool valid = true;
    const auto* lastSource = IsCellInterior() && interiorData ? GetFile(-1) : nullptr;
    for (auto* node = GetSourceFiles(); node && node->m_item; node = node->m_pkNext)
    {
        auto* file = node->m_item->GetParentTESFile();
        if (!file || !file->IsMasterFile())
        {
            if (cCellState <= 2 && !IsCellInterior())
                valid = false;
            continue;
        }
        const unsigned offset = file->GetMasterList_00464df0()->IsEmpty() ? GetTempDataOffset() : 0;
        bool positioned = offset && file->SetOffset(offset);
        // DATA saved the source CELL offset, not necessarily a TOFT offset.
        // An override may have replaced it. Never trust it for a different
        // source or a record whose remapped identity no longer matches.
        if (!positioned && lastSource && node->m_item == lastSource && interiorData->m_uiTrailingValue)
            positioned = file->SetOffset(interiorData->m_uiTrailingValue) &&
                file->m_currentform.form == FnvTES::CellGroups::Cell && file->GetFormID() == GetFormID();
        if ((!positioned && !file->FindForm(this)) || !LoadTempDataFromFile(file))
            valid = false;
    }
    if (!valid)
        return false;
    TESObjectCELL_SetHasTempData(true);
    // PC slot 34. 004534f0 before and after it is an empty ret 4.
    InitItem();
    return true;
}

bool __cdecl TESObjectCELL_FindLandDataInFile(TESFile* file)
{
    if (!file || !file->m_pFile || file->m_currentform.form != FnvTES::CellGroups::Cell)
        return false;
    unsigned land = 0;
    const bool ok = FnvTES::CellGroups::WalkTemporary(*file->m_pFile, file->bMustEndianConvert,
        file->m_filesize, file->GetOffset(), file->GetFormID(),
        [file](unsigned id) { return MapCellLabel(file, id); },
        [&land](const FnvTES::CellGroups::Record& record) {
            if (!land && record.header.form == FnvTES::CellGroups::Land)
                land = record.offset;
            return true;
        });
    return ok && land && file->SetOffset(land);
}
