// Native PC master/plugin form scan (0x00467780).
#include "fnv_tes_metadata.h"
#include "TES_RETURN_CODE.h"

unsigned int DAT_011c3f24 = 0;
unsigned int DAT_011c3f28 = 0;
TESObjectCELL* DAT_011c3f30 = nullptr;
TESWorldSpace* DAT_011c3f34 = nullptr;
TESTopicInfo* DAT_011c3f38 = nullptr;
TESWaterForm* DAT_011ca53c = nullptr; // GenerateDefaultObjects owns the default record.

namespace {
void RegisterRecordEditorID(TESForm* form)
{
    if (!form)
        return;
    const int type = form->GetFormType();
    if (type == 0x2a || type == 0x2b || (type >= 0x3a && type <= 0x40) || type == 0x69)
        return;

    // The original dispatches through TESForm slot 76 (also called
    // GetName in the matching headers), not TESFullName's display text.
    TESForm::RegisterEditorID(static_cast<const TESForm*>(form)->GetName(), form);
}
}

bool TESDataHandler::TESDataHandler_ConstructObjectList(TESFile* file, bool noExistingForms)
{
    if (!file || !file->OpenTESFile(NiFile::READ_ONLY, false))
    {
        ReportDataHandlerError(4);
        return false;
    }

    DAT_011c3f30 = nullptr;
    DAT_011c3f34 = nullptr;
    DAT_011c3f38 = nullptr;
    ucGameSettingsLoadState = 0;

    bool valid = file->GetFormData()->form == FnvTES::TES4;
    bool more = valid;
    while (more)
    {
        const auto record = *file->GetFormData();
        bool advance = true;
        bool stop = false;
        if (record.form == FnvTES::GRUP)
        {
            if (!FnvTES::FormGroupLoadsAtStartup(record, file->IsMasterFile()))
            {
                advance = false;
                more = file->IsGroupOpen(); // retail NextGroup; skip the whole span
            }
        }
        else if (record.form == FnvTES::TOFT)
        {
            const auto offset = record.iFormID;
            if (offset == 0xffffffffu || offset == 0xfffffffeu)
                stop = true; // the -2 retail PC callback has no side effects
            else if (DAT_011c3f38)
                DAT_011c3f38->iFileOffset = offset;
            else if (DAT_011c3f34)
                DAT_011c3f34->AdjustCellOffsets(file, offset - file->GetOffset() + FnvTES::RecordBytes);
            else if (DAT_011c3f30 && file->GetMasterList_00464df0()->IsEmpty())
                DAT_011c3f30->SetTempDataOffset(offset);
        }
        else if (!ConstructObject(file, noExistingForms, nullptr, false))
            valid = false;
        else
            RegisterRecordEditorID(TESForm::GetFormByID(file->GetFormID()));

        ++DAT_011c3f28;
        if (stop)
            break;
        if (advance)
            more = file->NextForm(true);
        if (!more && file->m_lastError != TES_RETURN_CODE_TES_ERROR_NONE)
            valid = false;
    }

    if (!file->CloseTESFile())
    {
        ReportDataHandlerError(4);
        return false;
    }
    return valid;
}
