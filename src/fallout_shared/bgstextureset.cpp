
// Fallout: New Vegas decompilation: fallout_shared/bgstextureset.cpp.
#include "bgstextureset_packet.h"
#include "../../include/NiPointer.h"
#include "../../include/NiTexture.h"
#include "../../include/BSShaderManager.h"
#include <cstring>

// Remaining unit-local form helpers; texture dispatch belongs to BGSTextureSet.
struct BGSTextureSetMethods : public BGSTextureSet
{
    void* DeleteTextureSet(unsigned int flags);
    void SetFullNameByType(int aeType, const char* apFilename);
    void SaveTextureSet();
    bool CompareTextureSet(TESForm* apCompare);
    void CopyFromTextureSet(TESForm* apCopy);
};

// @fnv 0x005922e0
// pdb: BGSTextureSet::BGSTextureSet | BGSTextureSet.obj | retail, upstream name already matches, high
BGSTextureSet::BGSTextureSet()
{
    ResetFormData();
    SetFormType(ENUM_FORM_ID_TXST_ID);
}

// @fnv 0x00592450
// pdb: BGSTextureSet::InitializeData | BGSTextureSet.obj | retail, vtable slot, high
// pdb locals: i
void BGSTextureSet::ResetFormData()
{
    for (int i = 0; i < 6; i++)
        pTextures[i].Init();
    m_pDecalData = 0;
    iFlags = 0;
    FillBytes(m_ppTextureFileEntries, 0, sizeof(m_ppTextureFileEntries));
}

// Frees all six textures, deletes the decal data object if present, and clears the flags.
// @fnv 0x005924d0
// pdb: BGSTextureSet::ClearData | BGSTextureSet.obj | retail, upstream name already matches, high
// pdb locals: i
void BGSTextureSet::ClearData()
{
    int i;
    for (i = 0; i < 6; i++)
        pTextures[i].Free();
    void* pX;
    void* pY = this->m_pDecalData;
    pX = pY;
    pX ? ((DecalDataDeleter*)pX)->DeleteThis(1) : 0;
    iFlags = 0;
}

// Shader order differs from the six physical TXST entries (PC 592E70/593030).
static TESTexture* TextureForShaderSlot(BGSTextureSet& set, BSShaderProperty::TextureTypeEnum type)
{
    static const unsigned char slots[] = {0, 1, 3, 4, 5, 2};
    const unsigned int index = static_cast<unsigned int>(type);
    return index < 6 ? &set.pTextures[slots[index]] : nullptr;
}

// @fnv 0x00592e70
const char* BGSTextureSet::GetTexture(BSShaderProperty::TextureTypeEnum aeTextureType)
{
    TESTexture* entry = TextureForShaderSlot(*this, aeTextureType);
    const char* name = entry ? entry->GetTextureResourceName() : nullptr;
    return name && *name ? name : nullptr;
}

// Queues each non-null texture in the set to the model loader with the given priority and queued file.
// @fnv 0x005930e0
// src: XBOX_RETAIL_PDB 0x005930e0
// pdb: BGSTextureSet::QueueTextureSet | BGSTextureSet.obj | retail, call graph (shared callers), high
// pdb params: aePriority, apParent, abNoSpecular
// pdb locals: i
void BGSTextureSet::QueueTextureSet(int aePriority, QueuedFile* apParent, bool abNoSpecular)
{
    for (int i = 0; i < 6; i++)
    {
        if (m_ppTextureFileEntries[i])
            g_modelLoader->QueueTexture(m_ppTextureFileEntries[i], aePriority, apParent);
    }
}

// Creates the null texture set once, assigns it ref ID 40 and editor ID "NullTextureSet", and registers it with the data handler.
// @fnv 0x00593140
// src: XBOX_RETAIL_PDB 0x00593140
// pdb: BGSTextureSet::CreateNullTextureSet | BGSTextureSet.obj | retail, string-set bridge, high
void BGSTextureSet::CreateNullTextureSet()
{
    if (!s_pNullTextureSet)
    {
        s_pNullTextureSet = new BGSTextureSet;
        s_pNullTextureSet->SetRefID(40, true);
        s_pNullTextureSet->SetEditorID_AtRuntime("NullTextureSet");
        ((TESDataHandlerForms*)g_dataHandler)->AddFormToDataHandler(s_pNullTextureSet);
    }
}

// @fnv 0x005928a0
// pdb: BGSTextureSet::Load | BGSTextureSet.obj | retail, vtable slot, high
// pdb params: apFile
// pdb locals: chunkid, pMessage, pnormalfilename, pspecularfilename, i, pfilename, ptexfile, directoryHash, pstandardPath, fileHash, ilength
bool BGSTextureSet::LoadForm(TESFile* apFile)
{
    LoadRecordHeader(apFile);
    SetInitializationState(false);
    int chunk;
    while (chunk = apFile->GetChunkID())
    {
        switch (chunk)
        {
        case 0x44494445: {
            char* editorID = (char*)_alloca(apFile->GetChunkSize());
            apFile->GetChunkData(editorID, 512);
            SetEditorID_AtRuntime(editorID);
            break;
        }
        case 0x444e424f:
            readOBNDSubRecord(apFile);
            break;
        case 0x30305854:
            TESTextureLoader::ReadTextureData(&pTextures[0], apFile);
            break;
        case 0x31305854:
            TESTextureLoader::ReadTextureData(&pTextures[1], apFile);
            break;
        case 0x32305854:
            TESTextureLoader::ReadTextureData(&pTextures[2], apFile);
            break;
        case 0x33305854:
            TESTextureLoader::ReadTextureData(&pTextures[3], apFile);
            break;
        case 0x34305854:
            TESTextureLoader::ReadTextureData(&pTextures[4], apFile);
            break;
        case 0x35305854:
            TESTextureLoader::ReadTextureData(&pTextures[5], apFile);
            break;
        case 0x4d414e44:
            ((TESFileChunkData16*)apFile)->GetChunkData(&iFlags);
            break;
        case 0x54444f44:
            if (!m_pDecalData)
                m_pDecalData = new DecalData;
            m_pDecalData->Load(apFile);
            break;
        }
        if (!apFile->NextChunk())
            break;
    }
    for (int i = 0; i < 6; i++)
    {
        const char* pTexturePath = pTextures[i].GetTextureResourceName();
        if (pTexturePath && *pTexturePath)
        {
            char fullPath[260];
            TaskQueueInterface::CopyStringToBuffer(fullPath, 260, "Data\\Textures\\");
            strcat_s(fullPath, 260, pTexturePath);
            char path[260];
            CleanPath(fullPath, path, 260);
            FileNameHash directory, file;
            FileNameHash::CreateDirectoryAndFileHashes(path, directory, file);
            m_ppTextureFileEntries[i] =
                ArchiveManager::FindFileEntry(ARCHIVE_TYPE_INDEX_TEXTURES, directory, file, path);
        }
    }
    return true;
}

// @fnv 0x00593210
// src: COMMUNITY 0x00593210
void BGSTextureSet_ClearNullTextureSet()
{
    BGSTextureSet::s_pNullTextureSet = 0;
}

// @fnv 0x00593220
// src: COMMUNITY 0x00593220
BGSTextureSet* __cdecl BGSTextureSet_GetNullTextureSet()
{
    return BGSTextureSet::s_pNullTextureSet;
}

void __cdecl _Deallocate(void*);
struct S591140
{
    void FUN_00591170();
    void* FUN_00591140(unsigned int);
};
// Calls FUN_00591170, deallocates this when flags has bit 1 set, and returns this.
// @fnv 0x00591140
// pdb: MESSAGEBOX_BUTTON::`scalar deleting destructor' | BGSMessage.obj | debug, object-file gap fill, medium
void* S591140::FUN_00591140(unsigned int flags)
{
    FUN_00591170();
    if (flags & 1)
        _Deallocate(this);
    return this;
}

void __cdecl _delete(void*, unsigned int);
// Destroys the texture set, frees it when flags has bit 1 set, and returns this.
// @fnv 0x00592380
// pdb: BGSTextureSet::`scalar deleting destructor' | BGSTextureSet.obj | retail, vtable slot, high
void* BGSTextureSetMethods::DeleteTextureSet(unsigned int flags)
{
    BGSTextureSet::~BGSTextureSet();
    if (flags & 1)
        _delete(this, 0xa0);
    return this;
}

// If aeType is below 6, assigns the filename to that texture entry.
// @fnv 0x00592cc0
void BGSTextureSetMethods::SetFullNameByType(int aeType, char const* apFilename)
{
    if (aeType < 6)
        pTextures[aeType].SetTexture(apFilename);
}

struct FUN_0048e370_obj
{
    void TESTexture_Save(unsigned int);
};
struct FUN_00593320_shell
{
    void DecalData_Save(void*);
};
void __cdecl TESForm_AddChunk_00485950(unsigned int, unsigned int);
extern unsigned int DAT_0118c574[6];
// @fnv 0x00592810
// pdb: BGSTextureSet::Save | BGSTextureSet.obj | retail, vtable slot, high
// pdb locals: i
void BGSTextureSetMethods::SaveTextureSet()
{
    int i;
    TESForm::BeginFormRecord();
    for (i = 0; i < 6; ++i)
        ((FUN_0048e370_obj*)&pTextures[i])->TESTexture_Save(DAT_0118c574[i]);
    if (m_pDecalData)
        ((FUN_00593320_shell*)m_pDecalData)->DecalData_Save((void*)0x54444f44);
    TESForm_AddChunk_00485950(0x4d414e44, iFlags);
    TESForm::FinishFormRecord();
}

struct FUN_005e79a0_t : public TESForm
{
    bool TESForm_CompareAllComponents(TESForm*);
};

struct FUN_005932e0_shell
{
    bool DecalData_Compare(void*);
};

struct FUN_005926f0_entry
{
    virtual void FUN_0() = 0;
    virtual void FUN_1() = 0;
    virtual void FUN_2() = 0;
    virtual bool Compare(void*) = 0;
};

// @fnv 0x005926f0
// pdb: BGSTextureSet::Compare | BGSTextureSet.obj | retail, vtable slot, high
// pdb params: apCompare
// pdb locals: pcompare, i
bool BGSTextureSetMethods::CompareTextureSet(TESForm* apCompare)
{
    BGSTextureSet* pcompare = dynamic_cast<BGSTextureSet*>(apCompare);
    int i;

    if (!pcompare)
        return true;

    for (i = 0; i < 6; ++i)
    {
        if (reinterpret_cast<FUN_005926f0_entry*>(&pTextures[i])
                ->Compare(reinterpret_cast<void*>(&pcompare->pTextures[i])))
            return true;
    }

    if (reinterpret_cast<FUN_005932e0_shell*>(pcompare->m_pDecalData))
    {
        if (!m_pDecalData)
            return true;

        if (reinterpret_cast<FUN_005932e0_shell*>(m_pDecalData)->DecalData_Compare(reinterpret_cast<FUN_005932e0_shell*>(pcompare->m_pDecalData)))
            return true;
    }
    else if (m_pDecalData)
    {
        return true;
    }

    if (iFlags != pcompare->iFlags)
        return true;

    if (reinterpret_cast<FUN_005e79a0_t*>(this)->TESForm_CompareAllComponents(pcompare))
        return true;

    return false;
}

struct DecalDataOwned : public DecalData
{
    ~DecalDataOwned();
};

struct DecalDataCopier
{
    void Copy(DecalData* apCopy);
};

// Copies the six texture entries, the decal data and the flags from another BGSTextureSet, then copies the bound object.
// @fnv 0x00592560
// pdb: BGSTextureSet::Copy | BGSTextureSet.obj | retail, vtable slot, high
// pdb params: apCopy
// pdb locals: pcopy, i
void BGSTextureSetMethods::CopyFromTextureSet(TESForm* apCopy)
{
    BGSTextureSet* pSourceTextureSet = dynamic_cast<BGSTextureSet*>(apCopy);
    if (!pSourceTextureSet)
        return;
    for (int i = 0; i < 6; i++)
        ((BaseFormComponent*)&pTextures[i])->CopyFromBase(&pSourceTextureSet->pTextures[i]);
    if (pSourceTextureSet->m_pDecalData)
    {
        if (!m_pDecalData)
            m_pDecalData = new DecalData;
        ((DecalDataCopier*)m_pDecalData)->Copy(pSourceTextureSet->m_pDecalData);
    }
    else if (m_pDecalData)
    {
        delete (DecalDataOwned*)m_pDecalData;
        m_pDecalData = 0;
    }
    iFlags = pSourceTextureSet->iFlags;
    TESForm::CopyFrom(pSourceTextureSet);
}
// @fnv 0x00592f30
void BGSTextureSet::GetTexture(BSShaderProperty::TextureTypeEnum aeTextureType, NiPointer<NiTexture>& arspTexture)
{
    NiPointer<NiTexture> spTexture = 0;
    const char* pFilename = GetTexture(aeTextureType);
    if (pFilename && *pFilename)
    {
        char acPath[0x104];
        strcpy_s(acPath, sizeof(acPath), "Data\\Textures\\");
        strcat_s(acPath, sizeof(acPath), pFilename);
        BSShaderManager::GetTexture(acPath, true, spTexture, true, false);
    }
    arspTexture = spTexture;
}

// @fnv 0x00593030
void BGSTextureSet::SetTexture(BSShaderProperty::TextureTypeEnum aeTextureType, const char* name)
{
    TESTexture* entry = TextureForShaderSlot(*this, aeTextureType);
    if (entry)
        entry->SetTexture(name);
}
