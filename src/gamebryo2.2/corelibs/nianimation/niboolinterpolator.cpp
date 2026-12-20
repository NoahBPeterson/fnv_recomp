#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiBoolData.h"
#include "../../../../include/NiBoolInterpolator.h"
#include "../../../../include/NiStream.h"

// src/gamebryo2.2/corelibs/nianimation/niboolinterpolator.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/niboolinterpolator.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

// @fnv 0x00a53070
// src: GUESS 0x00a53070 (confidence: high)
int __stdcall NiBoolInterpolator_ReturnConstant_5(unsigned short usChannel)
{
    return 5;
}

// @fnv 0x00a53080
unsigned int NiBoolInterpolator::GetColorKeyCount(unsigned short usChannel) const
{
    NiBoolData* p = m_spBoolData.m_pObject;
    if (!p)
        return 0;
    return p->m_uiNumKeys;
}

// @fnv 0x00a53090
NiAnimationKey* NiBoolInterpolator::GetChannelKeys(unsigned short usChannel) const
{
    NiBoolData* p = m_spBoolData.m_pObject;
    if (!p)
        return 0;
    return reinterpret_cast<NiAnimationKey*>(p->m_pkKeys);
}

#include "NiBoolDataPointer.inl"
void __cdecl bhkCharacterProxy_IsEqual();
void __cdecl FUN_00a3cbf0();

// @fnv 0x00a3c5b0
// src: XBOX_PDB 0x00a3c5b0
bool NiBoolInterpolator::RegisterStreamables(NiStream& stream)
{
    if (!NiKeyBasedInterpolator::RegisterStreamables(stream))
        return false;
    if (NiBoolData* data = m_spBoolData.m_pObject)
        data->RegisterStreamables(stream);
    return true;
}

// PC A43330 ends in A89AF0. A53600 has already consumed the object ID.
void NiBoolInterpolator::LinkObject(NiStream& stream)
{
    NiKeyBasedInterpolator::LinkObject(stream);
}

// @fnv 0x00a531a0
// src: XBOX_RETAIL_PDB 0x00a531a0
// pdb: NiBoolInterpolator::SetPoseValue | NiBoolInterpolator.obj | retail, object-file gap fill, high
// pdb params: bPoseValue
void NiBoolInterpolator::SetPoseValue(bool bPoseValue)
{
    m_spBoolData = 0;
    m_bBoolValue = bPoseValue;
}

void __cdecl FUN_00a537a0(float m_fStartTime, float m_fMaximumDistance);

// @fnv 0x00a531f0
// pdb: NiBoolInterpolator::RegisterStreamables | NiBoolInterpolator.obj | retail, object-file gap fill, high
// pdb params: kStream
void NiBoolInterpolator::SetActiveTimeRange(float afArg1, float afArg2)
{
    if (m_spBoolData.m_pObject)
    {
        // The shared class does not yet declare the range-key operation.
        typedef void (__thiscall* AddBooleanKeyFunction)(NiBoolData*, float, float);
        reinterpret_cast<AddBooleanKeyFunction>(&FUN_00a537a0)(m_spBoolData.m_pObject, afArg1, afArg2);
    }
}


// The shared class inherits IsPoseValue without declaring this override.
// @fnv 0x00a530a0
unsigned char __fastcall IsBoolPoseValue(const NiBoolInterpolator* self, int, int unused)
{
    if (self->m_spBoolData.m_pObject != 0)
        return 0;

    return self->m_bBoolValue != NiInterpolator::INVALID_BOOL;
}

// @fnv 0x00a53680
// pdb: NiBoolInterpolator::SaveBinary | NiBoolInterpolator.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiBoolInterpolator::SaveBinary(NiStream& stream)
{
    NiKeyBasedInterpolator::SaveBinary(stream);
    NiBinaryStream* out = stream.m_pkOstr;
    unsigned int size = 1;
    out->m_uiAbsoluteCurrentPos += out->m_pfnWrite(out, &m_bBoolValue, 1, &size, 1);
    stream.SaveLinkID(m_spBoolData.m_pObject);
}

struct FUN_00a536d0_arr
{
    int unk00;
    int unk04;
    unsigned short m_usCapacity;
    unsigned short m_usElementCount;
    unsigned short boolValue;
    unsigned short m_usGrowBy;
    void FUN_0096ad30(unsigned int newSize);
    void FUN_0096ae90(unsigned int index, void* item);
};

void* NiViewerStrings_NiGetViewerString_Title(int value);
void* NiGetViewerString_00a7d410(const char* pcPrefix, unsigned int ucValue);
void* NiGetViewerString_00a7d5a0(const char* pcPrefix, void* pvValue);
extern int DAT_011f404c;

// @fnv 0x00a536d0
// pdb: NiBoolInterpolator::GetViewerStrings | NiBoolInterpolator.obj | retail, string-set bridge, high
// pdb params: pkStrings
void NiBoolInterpolator::GetViewerStrings(NiViewerStringsArray* pkStrings)
{
    FUN_00a536d0_arr* pArr = reinterpret_cast<FUN_00a536d0_arr*>(pkStrings);
    void* v;
    unsigned int idx;

    reinterpret_cast<void (__thiscall*)(NiKeyBasedInterpolator*, NiViewerStringsArray*)>(&FUN_00a3cbf0)(this, pkStrings);
    v = NiViewerStrings_NiGetViewerString_Title(DAT_011f404c);
    idx = pArr->m_usElementCount;
    if (idx >= pArr->m_usCapacity)
    {
        pArr->FUN_0096ad30(idx + pArr->m_usGrowBy);
    }
    pArr->FUN_0096ae90(idx, &v);

    v = NiGetViewerString_00a7d410("m_bBoolValue", m_bBoolValue);
    idx = pArr->m_usElementCount;
    if (idx >= pArr->m_usCapacity)
    {
        pArr->FUN_0096ad30(idx + pArr->m_usGrowBy);
    }
    pArr->FUN_0096ae90(idx, &v);

    void* pBoolData = m_spBoolData.m_pObject;
    v = NiGetViewerString_00a7d5a0("m_spBoolData", pBoolData);
    idx = pArr->m_usElementCount;
    if (idx >= pArr->m_usCapacity)
    {
        pArr->FUN_0096ad30(idx + pArr->m_usGrowBy);
    }
    pArr->FUN_0096ae90(idx, &v);
}

// @fnv 0x00a53220
// pdb: NiBoolInterpolator::IsEqual | NiBoolInterpolator.obj | retail, upstream name already matches, high
// pdb params: pkObject
// pdb locals: pkDest
bool NiBoolInterpolator::IsEqual(NiObject* pkObject) const
{
    NiBoolInterpolator* other = static_cast<NiBoolInterpolator*>(pkObject);
    if (!reinterpret_cast<bool (__thiscall*)(const NiKeyBasedInterpolator*, NiObject*)>(&bhkCharacterProxy_IsEqual)(this, pkObject))
        return false;
    if (m_bBoolValue != other->m_bBoolValue)
        return false;
    NiBoolData* data = m_spBoolData.m_pObject;
    if ((m_spBoolData.m_pObject && !other->m_spBoolData.m_pObject) || (!m_spBoolData.m_pObject && other->m_spBoolData.m_pObject))
        return false;
    if (m_spBoolData.m_pObject)
    {
        NiBoolData* otherData = other->m_spBoolData.m_pObject;
        if (!static_cast<const NiObject*>(data)->IsEqual(otherData))
            return false;
    }
    return true;
}

// @fnv 0x00a532d0
// pdb: NiBoolInterpolator::NiBoolInterpolator | NiBoolInterpolator.obj | retail, call graph, medium
// pdb params: pkBoolData
NiBoolInterpolator::NiBoolInterpolator(bool bFlag) throw() : m_bBoolValue(bFlag)
{
    m_uiLastIdx = 0;
}

int __cdecl NiBoolKey_GenInterp(float fValue, BooleanKey* pkKeys, unsigned int eType, unsigned int uiArg3,
                                  void* pArg4, unsigned char ucSize);
// @fnv 0x00a533c0
// pdb: NiBoolInterpolator::Update | NiBoolInterpolator.obj | retail, object-file gap fill, high
// pdb params: fTime, pkInterpTarget, bValue
// pdb locals: uiNumKeys, pkKeys, ucSize, eType, bInterpValue
bool NiBoolInterpolator::UpdateBool(float fTime, NiObjectNET* pkInterpTarget, bool& bValue)
{
    unsigned char* pucOut = reinterpret_cast<unsigned char*>(&bValue);
    unsigned char& boolValue = m_bBoolValue;
    if (m_fLastTime == fTime)
    {
        if (boolValue == NiInterpolator::INVALID_BOOL)
        {
            *pucOut = 0;
            return false;
        }
        *pucOut = (boolValue != 0);
        return true;
    }

    NiBoolData* pData = m_spBoolData.m_pObject;
    if (pData != 0)
    {
        unsigned int uiOther = pData->m_eType;
        unsigned int ItemUpdateArray = pData->m_uiNumKeys;
        unsigned char ucFlag = pData->m_ucKeySize;
        BooleanKey* pkKeys = pData->m_pkKeys;
        if (ItemUpdateArray > 0)
        {
            boolValue = ((unsigned char)NiBoolKey_GenInterp(fTime, pkKeys, uiOther, ItemUpdateArray, &m_uiLastIdx, ucFlag) != 0);
        }
    }

    if (boolValue == NiInterpolator::INVALID_BOOL)
    {
        *pucOut = 0;
        return false;
    }
    *pucOut = (boolValue != 0);
    m_fLastTime = fTime;
    return true;
}

void __cdecl NiCollisionObject_CopyMembers();

// @fnv 0x00aa0ab0
// src: XBOX_PDB 0x00aa0ab0
// pdb: NiKeyBasedInterpolator::CopyMembers | NiKeyBasedInterpolator.obj | debug, upstream name already matches, high
// pdb params: pkDest, kCloning
void __cdecl NiKeyBasedInterpolator_CopyMembers()
{
    NiCollisionObject_CopyMembers();
}

NiBoolInterpolator::NiBoolInterpolator() throw() : NiBoolInterpolator(static_cast<NiBoolData*>(nullptr))
{}

// @fnv 0x00a53590
// pdb: NiBoolInterpolator::CreateClone | NiBoolInterpolator.obj | retail, object-file gap fill, high
// pdb params: kCloning
// pdb locals: pkObject
NiObject* NiBoolInterpolator::MakeClone(CloningProcess& kCloning)
{
    NiBoolInterpolator* p = new NiBoolInterpolator;
    CopyMembers(p, kCloning);
    return p;
}

// @fnv 0x00a53600
// pdb: NiBoolInterpolator::LoadBinary | NiBoolInterpolator.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiBoolInterpolator::LoadBinary(NiStream& kStream)
{
    NiKeyBasedInterpolator::LoadBinary(kStream);
    NiBinaryStream* in = kStream.m_pkIstr;
    unsigned int size = 1;
    in->m_uiAbsoluteCurrentPos += in->m_pfnRead(in, &m_bBoolValue, 1, &size, 1);
    m_spBoolData = static_cast<NiBoolData*>(kStream.DeserializeObject());
}

struct BKey
{
    float m_fTime;
    unsigned char m_bValue;
    static BKey* GetKeyPointerByIndex(BKey* p, unsigned i, unsigned char s)
    {
        return (BKey*)((char*)p + i * s);
    }
};

// Resolves the boolean data into m_bBoolValue, clearing m_spBoolData when keys are absent or all values are constant.
// @fnv 0x00a530c0
// pdb: NiBoolInterpolator::Collapse | NiBoolInterpolator.obj | retail, upstream name already matches, high
// pdb locals: uiNumKeys, pkKeys, ucSize, eType, bValue, bCollapse, ui
void NiBoolInterpolator::Collapse()
{
    if (m_spBoolData)
    {
        unsigned int uiNumKeys;
        int eRequestType;
        unsigned char ucKeyDataSize;
        eRequestType = m_spBoolData->m_eType;
        ucKeyDataSize = m_spBoolData->m_ucKeySize;
        uiNumKeys = m_spBoolData->m_uiNumKeys;
        BKey* pkKeys = reinterpret_cast<BKey*>(m_spBoolData->m_pkKeys);
        if (uiNumKeys == 0)
        {
            m_spBoolData = 0;
            m_bBoolValue = NiInterpolator::INVALID_BOOL;
        }
        else
        {
            unsigned char ucFirstValue = BKey::GetKeyPointerByIndex(pkKeys, 0, ucKeyDataSize)->m_bValue;
            bool bConstant;
            if (uiNumKeys == 1)
                bConstant = true;
            else if (eRequestType == 1 || eRequestType == 5)
            {
                bConstant = true;
                for (unsigned int i = 1; bConstant && i < uiNumKeys; i++)
                    if (BKey::GetKeyPointerByIndex(pkKeys, i, ucKeyDataSize)->m_bValue != ucFirstValue)
                        bConstant = false;
            }
            else
                bConstant = false;
            if (bConstant)
            {
                m_spBoolData = 0;
                m_bBoolValue = ucFirstValue;
            }
        }
    }
}
