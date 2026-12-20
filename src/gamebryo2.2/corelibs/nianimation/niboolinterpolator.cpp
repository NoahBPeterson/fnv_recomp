#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiBoolData.h"
#include "NiBoolTrack.h"
#include "../../../../include/NiBoolInterpolator.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiViewerStrings.h"

// src/gamebryo2.2/corelibs/nianimation/niboolinterpolator.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/niboolinterpolator.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

// @fnv 0x00fb53c0
const NiRTTI NiBoolInterpolator::ms_RTTI("NiBoolInterpolator", &NiKeyBasedInterpolator::ms_RTTI);

// @fnv 0x00a532c0
const NiRTTI* NiBoolInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// Both Boolean interpolators use the same single-channel queries on PC.
bool NiBoolInterpolator::IsBoolValueSupported() const
{
    return true;
}

NiBoolInterpolator* NiBoolInterpolator::IsNiBoolInterpolator() const
{
    return const_cast<NiBoolInterpolator*>(this);
}

unsigned short NiBoolInterpolator::GetKeyChannelCount() const
{
    return 1;
}

NiAnimationKey::KeyType NiBoolInterpolator::GetKeyType(unsigned short) const
{
    const auto* data = m_spBoolData.m_pObject;
    return data ? data->m_eType : NiAnimationKey::NOINTERP;
}

unsigned char NiBoolInterpolator::GetColorKeySize(unsigned short) const
{
    const auto* data = m_spBoolData.m_pObject;
    return data ? data->m_ucKeySize : 0;
}

// @fnv 0x00a53070
NiAnimationKey::KeyContent NiBoolInterpolator::GetKeyContent(unsigned short) const
{
    return NiAnimationKey::BOOLKEY;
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

// @fnv 0x00a531f0
// pdb: NiBoolInterpolator::RegisterStreamables | NiBoolInterpolator.obj | retail, object-file gap fill, high
// pdb params: kStream
void NiBoolInterpolator::SetActiveTimeRange(float afArg1, float afArg2)
{
    if (m_spBoolData.m_pObject)
        m_spBoolData->GuaranteeKeysAtStartAndEnd(afArg1, afArg2);
}


// The shared class inherits IsPoseValue without declaring this override.
// @fnv 0x00a530a0
bool NiBoolInterpolator::GetChannelPosed(unsigned short) const
{
    return !m_spBoolData.m_pObject && m_bBoolValue != NiInterpolator::INVALID_BOOL;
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

// @fnv 0x00a536d0
void NiBoolInterpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiKeyBasedInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d410("m_bBoolValue", m_bBoolValue));
    AppendViewerString(*strings, NiGetViewerString_00a7d5a0("m_spBoolData", m_spBoolData.m_pObject));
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

    const auto* data = m_spBoolData.m_pObject;
    if (data && data->m_uiNumKeys)
        boolValue = NiTrackSampling::SampleBool(fTime, data->m_pkKeys, data->m_eType, data->m_uiNumKeys,
                                               &m_uiLastIdx, data->m_ucKeySize) != 0;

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
