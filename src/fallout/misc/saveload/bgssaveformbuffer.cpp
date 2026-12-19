#include "../../../../include/Actor.h"
#include "../../../../include/BGSSaveFormBuffer.h"
#include "../../../../include/TESForm.h"
#include "../../../../include/TESObjectREFR.h"
#include "bgssaveloadfile_types_BGSSaveLoadFile.h"

// src/fallout/misc/saveload/bgssaveformbuffer.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/fallout/misc/saveload/bgssaveformbuffer.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

// The 32-bit callers use several declarations for 0x00865e50. They all
// reach the same base writer; its last argument is unused on PC.
void BGSSaveFormBuffer::SaveData(void* data, int size, int flags)
{
    BGSSaveGameBuffer::SaveData(data, size, flags);
}

void BGSSaveFormBuffer::SaveData(void* data, unsigned int size, int flags)
{
    BGSSaveGameBuffer::SaveData(data, size, static_cast<unsigned int>(flags));
}

void BGSSaveFormBuffer::SaveData(void* data, unsigned short size, unsigned short flags)
{
    BGSSaveGameBuffer::SaveData(data, static_cast<unsigned int>(size), static_cast<unsigned int>(flags));
}

void BGSSaveFormBuffer::FUN_00865e50(void* data, unsigned int size, int flags)
{
    SaveData(data, size, flags);
}

unsigned int BGSSaveFormBuffer::StartVariableSizedValue()
{
    return BGSSaveGameBuffer::StartVariableSizedValue();
}

// Despite its reconstructed name, GetPos reserves the count marker too.
unsigned int BGSSaveFormBuffer::GetPos()
{
    return StartVariableSizedValue();
}

void BGSSaveFormBuffer::SetChunk(unsigned int value, unsigned int position)
{
    BGSSaveGameBuffer::SaveVariableSizedValue_00865ff0(value, position);
}

void BGSSaveFormBuffer::SaveVariableSizedValue(unsigned int value)
{
    BGSSaveGameBuffer::SaveVariableSizedValue(value);
}

void BGSSaveFormBuffer::SaveVariableSizedValue_00865ff0(int value, unsigned int position)
{
    BGSSaveGameBuffer::SaveVariableSizedValue_00865ff0(static_cast<unsigned int>(value), position);
}

TESForm* BGSSaveFormBuffer::GetForm()
{
    return pForm;
}

TESObjectREFR* BGSSaveFormBuffer::GetReference()
{
    return GetFormAsReference();
}

Actor* BGSSaveFormBuffer::GetActor()
{
    return GetActorReference();
}

// The low six bits already contain the saved form type.
// @fnv 0x00865aa0
void SetSaveSizeType(unsigned char& formInfo, unsigned int sizeType)
{
    formInfo = static_cast<unsigned char>((formInfo & 0x3f) | (sizeType << 6));
}

// 0x0084e3a0 is a folded getter for the field at +0x0c on Win32.
// TESObjectREFR::SaveGame measures bytes written between two calls.
unsigned int BGSSaveFormBuffer::GetSize()
{
    return iBufferPosition;
}

unsigned int BGSSaveFormBuffer::GetHavokWorldObjectCountInSceneGraph_0084e3a0()
{
    return GetSize();
}

// The return value is the record overhead, not the payload length.
// @fnv 0x00865b10
// pdb: BGSSaveFormBuffer::GetOverhead | BGSSaveFormBuffer.obj | debug, object-file gap fill, medium
// pdb locals: isizeTypeSize
unsigned int BGSSaveFormBuffer::GetOverhead()
{
    return sizeof(Header) + GetSizeTypeSize(GetSizeTypeForSize(iBufferPosition));
}

// Returns the buffer's form cast to TESObjectREFR if it is a reference, otherwise returns null.
// @fnv 0x00865b40
// pdb: BGSSaveFormBuffer::GetReference | BGSSaveFormBuffer.obj | retail, vtable slot, high
// pdb locals: pform
TESObjectREFR* BGSSaveFormBuffer::GetFormAsReference()
{
    TESForm* pform = GetForm();
    if (pform)
    {
        if (pform->GetIsReference())
        {
            return (TESObjectREFR*)pform;
        }
    }
    return 0;
}

// Returns the buffer's reference cast to Actor if it is an actor, otherwise returns null.
// @fnv 0x00865b80
// pdb: BGSSaveFormBuffer::GetActor | BGSSaveFormBuffer.obj | retail, vtable slot, high
// pdb locals: pref
Actor* BGSSaveFormBuffer::GetActorReference()
{
    TESObjectREFR* pref = GetReference();
    if (pref && pref->IsActor())
        return (Actor*)pref;
    return 0;
}

struct PackedFormID
{
    void __thiscall BGSNumericIDIndex_SetNumericID(unsigned int aiNumericID);
};
struct BGSFormInfo
{
    void __thiscall BGSSaveLoadFormInfo_SetFormType(unsigned int aeFormType);
};
// Stores the form ID, change flags, form type and version into this save-form buffer's fields.
// @fnv 0x00865ad0
// pdb: BGSSaveFormBuffer::SetHeader | BGSSaveFormBuffer.obj | debug, call graph (shared callers), medium
// pdb params: aiFormID, aiChangeFlags, aeFormType, acVersion
void BGSSaveFormBuffer::InitFormEntry(unsigned int aiFormID, unsigned int aiChangeFlags, unsigned int aeFormType,
                                      unsigned char acVersion)
{
    reinterpret_cast<PackedFormID*>(Header.formID)->BGSNumericIDIndex_SetNumericID(aiFormID);
    Header.changeFlags = aiChangeFlags;
    reinterpret_cast<BGSFormInfo*>(&Header.formInfo)->BGSSaveLoadFormInfo_SetFormType(aeFormType);
    Header.version = acVersion;
}

// @fnv 0x008659c0
// pdb: BGSSaveFormBuffer::BGSSaveFormBuffer | BGSSaveFormBuffer.obj | retail, upstream name already matches, high
BGSSaveFormBuffer::BGSSaveFormBuffer() : BGSSaveGameBuffer(), Header{}, pForm(nullptr)
{
    // The original header constructor clears its three ID bytes, flags, type and version.
}

// @fnv 0x00865a30
// pdb: BGSSaveFormBuffer::Save | BGSSaveFormBuffer.obj | retail, upstream name already matches, high
// pdb params: apFile
// pdb locals: esizeType, isize
void BGSSaveFormBuffer::Save(SaveLoadFile* apFile)
{
    const unsigned int size = iBufferPosition;
    const unsigned int sizeType = GetSizeTypeForSize(size);
    SetSaveSizeType(Header.formInfo, sizeType);
    apFile->Write(&Header, sizeof(Header));
    WriteValueByType(apFile, size, sizeType);
    BGSSaveGameBuffer::Save(apFile, size);
}
