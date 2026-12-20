#include "NiRTTI.h"
#define FNV64_NIPOINTER_INLINE_BODIES
#include "../../../../include/NiPointer.h"
#include "../../../../include/NiQuaternionInterpolator.h"
#undef FNV64_NIPOINTER_INLINE_BODIES
#include "NiRefObject_inline.h"
#include "NiViewerStrings.h"
#include <cfloat>
#include <cstring>
#include "../../../../include/NiKeyBasedInterpolator.h"
#include "../../../../include/NiQuaternion.h"
#include "../../../../include/NiTransformKeys.h"
#include "../../../../include/NiRefObject.h"
#include "../../../../include/NiRotData.h"
#include "../../../../include/NiStream.h"

// src/gamebryo2.2/corelibs/nianimation/niquaternioninterpolator.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/niquaternioninterpolator.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

unsigned short NiQuaternionInterpolator::GetKeyChannelCount() const
{
    return 1;
}

unsigned int NiQuaternionInterpolator::GetColorKeyCount(unsigned short) const
{
    const auto* data = m_spQuaternionData.m_pObject;
    return data ? data->m_uiNumKeys : 0;
}

NiAnimationKey::KeyType NiQuaternionInterpolator::GetKeyType(unsigned short) const
{
    const auto* data = m_spQuaternionData.m_pObject;
    return data ? data->m_eType : NiAnimationKey::NOINTERP;
}

// @fnv 0x00a487e0
NiAnimationKey::KeyContent NiQuaternionInterpolator::GetKeyContent(unsigned short) const
{
    return NiAnimationKey::ROTKEY;
}

NiAnimationKey* NiQuaternionInterpolator::GetChannelKeys(unsigned short) const
{
    const auto* data = m_spQuaternionData.m_pObject;
    return data ? reinterpret_cast<NiAnimationKey*>(data->m_pkKeys) : nullptr;
}

unsigned char NiQuaternionInterpolator::GetColorKeySize(unsigned short) const
{
    const auto* data = m_spQuaternionData.m_pObject;
    return data ? data->m_ucKeySize : 0;
}

// @fnv 0x00a48960
// src: XBOX_PDB 0x00a48960
void NiQuaternionInterpolator::GuaranteeTimeRange_00a48960(float m_fStartTime, float m_fMaximumDistance)
{
    NiRotData* p = m_spQuaternionData.m_pObject;
    if (p)
        p->GuaranteeKeysAtStartAndEnd(m_fStartTime, m_fMaximumDistance);
}

const NiRTTI NiQuaternionInterpolator::ms_RTTI("NiQuaternionInterpolator", &NiKeyBasedInterpolator::ms_RTTI);

// @fnv 0x00a48ab0
const NiRTTI* NiQuaternionInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

extern int DAT_010986f4;

// @fnv 0x00a48d70
NiQuaternionInterpolator* __cdecl CreateNiQuaternionInterpolator()
{
    NiQuaternionInterpolator* p = (NiQuaternionInterpolator*)NiMemObject::operator new(sizeof(NiQuaternionInterpolator));
    if (p)
    {
        p->NiKeyBasedInterpolator::NiKeyBasedInterpolator();
        *(int*)(p) = (int)&DAT_010986f4;
        std::memcpy(&p->m_kQuaternionValue, &NiInterpolator::INVALID_QUATERNION, sizeof(NiQuaternion));
        p->m_spQuaternionData.m_pObject = 0;
        p->m_uiLastIdx = 0;
        return p;
    }
    return 0;
}

// @fnv 0x00a48a20
void NiQuaternionInterpolator::SaveBinary(NiStream& stream)
{
    NiKeyBasedInterpolator::SaveBinary(stream);
    m_kQuaternionValue.SaveBinary(&stream);
    stream.SaveLinkID(m_spQuaternionData.m_pObject);
}

void __cdecl _delete(void*, unsigned int);

// @fnv 0x00a48dd0
void* __fastcall ReleaseQuaternionInterpolator(NiQuaternionInterpolator* self, void*, unsigned int uiDeleteFlags)
{
    NiRefObject* p = self->m_spQuaternionData.m_pObject;
    if (p)
    {
        if (InterlockedDecrement((long volatile*)&p->m_uiRefCount) == 0)
            p->DeleteThis();
    }
    self->NiKeyBasedInterpolator::~NiKeyBasedInterpolator();
    if (uiDeleteFlags & 1)
        _delete(self, sizeof(NiQuaternionInterpolator));
    return self;
}

// PC A92660 compares the four components in order, not the sign-equivalent rotation.
inline bool QuaternionEqual(const NiQuaternion& a, const NiQuaternion& b)
{
    return a.m_fW == b.m_fW && a.m_fX == b.m_fX && a.m_fY == b.m_fY && a.m_fZ == b.m_fZ;
}

// @fnv 0x00a48800
bool NiQuaternionInterpolator::GetChannelPosed(unsigned short) const
{
    return !m_spQuaternionData.m_pObject && !QuaternionEqual(m_kQuaternionValue, NiInterpolator::INVALID_QUATERNION);
}

inline void CopyQuaternionValue(NiQuaternion& dst, const NiQuaternion& src)
{
    memcpy(&dst, &src, sizeof(dst));
}

inline TimedRotationKey* NiRotData::ComputePositionAtTime(unsigned int& uiNumKeys, int& eType, unsigned char& ucSize) const
{
    uiNumKeys = m_uiNumKeys;
    eType = m_eType;
    ucSize = m_ucKeySize;
    return m_pkKeys;
}


inline void ClearQuaternionData(NiPointer<NiRotData>& data)
{
    if (data.m_pObject)
    {
        data.m_pObject->NiRefObject::DecRefCount();
        data.m_pObject = 0;
    }
}

// @fnv 0x00a48820
void NiQuaternionInterpolator::CollapseQuatInterp()
{
    if (m_spQuaternionData.m_pObject)
    {
        unsigned int uiNumKeys;
        int eType;
        unsigned char ucSize;
        TimedRotationKey* pkKeys = m_spQuaternionData.m_pObject->ComputePositionAtTime(uiNumKeys, eType, ucSize);
        if (uiNumKeys == 0)
        {
            ClearQuaternionData(m_spQuaternionData);
            CopyQuaternionValue(m_kQuaternionValue, NiInterpolator::INVALID_QUATERNION);
        }
        else
        {
            NiQuaternion kValue = pkKeys->m_kRotationValue;
            if (uiNumKeys != 1 || eType == 4)
            {
                if (eType != 1 && eType != 5)
                    return;
                bool bAllEqual = true;
                for (unsigned int i = 1; bAllEqual && i < uiNumKeys; i++)
                {
                    TimedRotationKey* pk = (TimedRotationKey*)((char*)pkKeys + i * ucSize);
                    if (pk->m_kRotationValue != kValue)
                        bAllEqual = false;
                }
                if (!bAllEqual)
                    return;
            }
            ClearQuaternionData(m_spQuaternionData);
            CopyQuaternionValue(m_kQuaternionValue, kValue);
        }
    }
}

// @fnv 0x00a48a50
bool NiQuaternionInterpolator::IsEqual(NiObject* object) const
{
    if (!NiKeyBasedInterpolator::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiQuaternionInterpolator*>(object);
    if (m_kQuaternionValue != other->m_kQuaternionValue)
        return false;
    auto* otherData = other->m_spQuaternionData.m_pObject;
    if (!m_spQuaternionData.m_pObject)
        return !otherData;
    return otherData && m_spQuaternionData->IsEqual(otherData);
}

// @fnv 0x00a48bc0
NiInterpolator* NiQuaternionInterpolator::CloneForTimeRange(float start, float end)
{
    auto* copy = static_cast<NiQuaternionInterpolator*>(NiInterpolator::CloneForTimeRange(start, end));
    if (m_spQuaternionData.m_pObject)
    {
        NiPointer<NiRotData> clipped;
        m_spQuaternionData->GetSequenceData(start, end, clipped);
        copy->m_spQuaternionData = clipped;
        copy->m_uiLastIdx = 0;
    }
    return copy;
}

// @fnv 0x00a48ea0
void NiQuaternionInterpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiKeyBasedInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    char prefix[] = "m_kQuaternionValue";
    AppendViewerString(*strings, m_kQuaternionValue.GetViewerString(prefix));
    AppendViewerString(*strings, NiGetViewerString_00a7d5a0("m_spQuaternionData", m_spQuaternionData.m_pObject));
}

inline bool NiQuaternionInterpolator::TimeHasChanged(float fTime)
{
    return m_fLastTime != fTime;
}

inline TimedRotationKey* NiQuaternionInterpolator::GetKeys(unsigned int& uiNumKeys, int& eType, unsigned char& ucSize) const
{
    if (m_spQuaternionData.m_pObject)
        return m_spQuaternionData.m_pObject->ComputePositionAtTime(uiNumKeys, eType, ucSize);
    uiNumKeys = 0;
    eType = 0;
    ucSize = 0;
    return 0;
}

// @fnv 0x00a48c80
bool NiQuaternionInterpolator::GetQuaternionAtTime(float fTime, NiObjectNET* pkInterpTarget, NiQuaternion& kValue)
{
    if (!TimeHasChanged(fTime))
    {
        CopyQuaternionValue(kValue, m_kQuaternionValue);
        if (QuaternionEqual(m_kQuaternionValue, NiInterpolator::INVALID_QUATERNION))
            return false;
        return true;
    }

    unsigned int uiNumKeys;
    int eType;
    unsigned char ucSize;
    TimedRotationKey* pkKeys = GetKeys(uiNumKeys, eType, ucSize);
    if (uiNumKeys > 0)
    {
        CopyQuaternionValue(m_kQuaternionValue, TimedRotationKey::InterpolatePosition(
            fTime, pkKeys, static_cast<NiAnimationKey::KeyType>(eType), uiNumKeys, m_uiLastIdx, ucSize));
    }

    if (QuaternionEqual(m_kQuaternionValue, NiInterpolator::INVALID_QUATERNION))
        return false;

    CopyQuaternionValue(kValue, m_kQuaternionValue);
    m_fLastTime = fTime;
    return true;
}

struct KeyTrackData
{
    float m_00;
    int unk04, unk08, unk0c, unk10, m_14, m_18, m_1c, unk20, unk24, unk28;
    unsigned char m_2c, m_2d, m_2e;
    float* m_30;
    float* m_34;
    float* m_38;
};

// @fnv 0x00a48ac0
void NiQuaternionInterpolator::GetInterpolatorTimeRange(float& begin, float& end) const
{
    float* outLo = &begin;
    float* outHi = &end;
    NiRotData* p = m_spQuaternionData.m_pObject;
    if (p)
    {
        unsigned int count = p->m_uiNumKeys;
        // Preserve the original volatile read of the interpolation type.
        int type = *(volatile int*)&p->m_eType;
        unsigned char stride = p->m_ucKeySize;
        KeyTrackData* base = (KeyTrackData*)p->m_pkKeys;
        if (count > 0)
        {
            if (type == 4)
            {
                float fKey;
                float lo = FLT_MAX;
                float hi = -FLT_MAX;
                unsigned char* pucStride = &base->m_2c;
                float** pk = &base->m_30;
                int iTrack = 3;
                do
                {
                    float* key = *pk;
                    fKey = key[0];
                    int iKeyCount = *(int*)((char*)pk - 0x1c);
                    unsigned char ucKeyStride = *pucStride;
                    if (fKey < lo)
                        lo = fKey;
                    fKey = *(float*)((char*)key + (iKeyCount - 1) * ucKeyStride);
                    if (fKey > hi)
                        hi = fKey;
                    pk++;
                    pucStride++;
                } while (--iTrack);
                *outLo = lo;
                *outHi = hi;
                return;
            }
            *outLo = base->m_00;
            *outHi = *(float*)((char*)base + (count - 1) * stride);
            return;
        }
    }
    *outLo = 0.0f;
    *outHi = 0.0f;
}

// The shared interpolator does not declare the original clone-copy helper.
void CopyQuaternionInterpolator();

inline NiQuaternionInterpolator* InitializeQuaternionInterpolator(NiQuaternionInterpolator* object)
{
    object->NiKeyBasedInterpolator::NiKeyBasedInterpolator();
    *(void**)object = &DAT_010986f4;
    CopyQuaternionValue(object->m_kQuaternionValue, NiInterpolator::INVALID_QUATERNION);
    object->m_spQuaternionData.m_pObject = 0;
    *(volatile unsigned int*)&object->m_uiLastIdx = 0;
    return object;
}

// @fnv 0x00a48e20
// pdb: NiQuaternionInterpolator::CreateClone | NiQuaternionInterpolator.obj | retail, object-file run extension, low
// pdb params: kCloning
// pdb locals: pkObject
NiObject* NiQuaternionInterpolator::MakeClone(CloningProcess& cloning)
{
    NiQuaternionInterpolator* storage = (NiQuaternionInterpolator*)NiMemObject::operator new(sizeof(NiQuaternionInterpolator));
    NiQuaternionInterpolator* clone = storage ? InitializeQuaternionInterpolator(storage) : 0;
    reinterpret_cast<void (__thiscall*)(NiQuaternionInterpolator*, NiQuaternionInterpolator*, CloningProcess*)>(
        &CopyQuaternionInterpolator)(this, clone, &cloning);
    return clone;
}
