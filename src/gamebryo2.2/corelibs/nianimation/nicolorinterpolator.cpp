// PC vtable 01096E14. The deleting destructor shares A48DD0 with the
// quaternion interpolator; the owned data is released by NiPointer.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "../../../../include/NiColorInterpolator.h"
#include "../../../../include/NiColorData.h"
#undef FNV64_NIPOINTER_INLINE_BODIES
#include "../../../../include/NiRefObject_inline.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiTrackRecords.h"
#include "../../../../include/NiTrackSampling.h"
#include "../../../../include/NiViewerStrings.h"
#include <cstring>

// @fnv 0x00a3bfb0
// pdb: NiColorInterpolator::Update | NiColorInterpolator.obj | retail, upstream name already matches, high
// pdb params: fTime, pkInterpTarget, kValue
// pdb locals: uiNumKeys, pkKeys, ucSize, eType
bool NiColorInterpolator::UpdateColorA(float fTime, NiObjectNET*, NiColorA& kValue)
{
    if (m_fLastTime == fTime)
    {
        kValue = m_kColorValue;
        if (m_kColorValue.operator==(NiInterpolator::INVALID_COLOR))
            return false;
        return true;
    }

    if (m_spColorData.m_pObject)
    {
        unsigned int uiNumKeys = m_spColorData.m_pObject->m_uiNumKeys;
        NiAnimationKey::KeyType eType = m_spColorData.m_pObject->m_eType;
        unsigned char ucKeySize = m_spColorData.m_pObject->m_ucKeySize;
        ColorAnimationKey* pkKeys = m_spColorData.m_pObject->m_pkKeys;
        if (uiNumKeys > 0)
            m_kColorValue = NiTrackSampling::Color(fTime, pkKeys, eType, uiNumKeys, m_uiLastIdx, ucKeySize);
    }

    if (m_kColorValue.operator==(NiInterpolator::INVALID_COLOR))
        return false;
    kValue = m_kColorValue;
    m_fLastTime = fTime;
    return true;
}

bool NiColorInterpolator::IsColorAValueSupported() const
{
    return true;
}

// @fnv 0x00a3bd10
NiColorInterpolator::NiColorInterpolator(NiColorData* data) throw()
    : m_kColorValue(NiInterpolator::INVALID_COLOR), m_spColorData(data), m_uiLastIdx(0)
{
}

// @fnv 0x00a3bd80
NiColorInterpolator::NiColorInterpolator(NiColorA value) throw()
    : m_kColorValue(value), m_spColorData(), m_uiLastIdx(0)
{
}

// @fnv 0x00a3bd70
const NiRTTI* NiColorInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

unsigned short NiColorInterpolator::GetKeyChannelCount() const
{
    return 1;
}

// @fnv 0x00a487f0
NiAnimationKey* NiColorInterpolator::GetChannelKeys(unsigned short) const
{
    const auto* data = m_spColorData.m_pObject;
    return data ? reinterpret_cast<NiAnimationKey*>(data->m_pkKeys) : nullptr;
}

// Clears m_spColorData and stores the given color value in m_kColorValue.
// @fnv 0x00a3bc60
void NiColorInterpolator::SetColorValue(NiColorA akColorValue)
{
    m_spColorData = nullptr;
    m_kColorValue = akColorValue;
}

// @fnv 0x00a3bcb0
void NiColorInterpolator::SetActiveTimeRange(float begin, float end)
{
    if (m_spColorData.m_pObject)
        m_spColorData->GuaranteeKeysAtStartAndEnd(begin, end);
}

// @fnv 0x00a3bce0
void NiColorInterpolator::SaveBinary(NiStream& stream)
{
    NiKeyBasedInterpolator::SaveBinary(stream);
    m_kColorValue.SaveBinary(stream);
    stream.SaveLinkID(m_spColorData.m_pObject);
}

// @fnv 0x00a3c130
NiObject* __cdecl NiColorInterpolator::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiColorInterpolator));
    return storage ? new (storage) NiColorInterpolator : nullptr;
}

// @fnv 0x00a48990
void NiColorInterpolator::LoadBinary(NiStream& stream)
{
    NiKeyBasedInterpolator::LoadBinary(stream);
    m_kColorValue.LoadBinary(stream);
    m_spColorData = static_cast<NiColorData*>(stream.DeserializeObject());
}

// PC A43330: LoadBinary has already consumed the data link.
void NiColorInterpolator::LinkObject(NiStream& stream)
{
    NiKeyBasedInterpolator::LinkObject(stream);
}

// @fnv 0x00a489f0
bool NiColorInterpolator::RegisterStreamables(NiStream& stream)
{
    if (!NiKeyBasedInterpolator::RegisterStreamables(stream))
        return false;
    if (m_spColorData.m_pObject)
        m_spColorData->RegisterStreamables(stream);
    return true;
}

// @fnv 0x00a3bdc0
void NiColorInterpolator::Collapse()
{
    const auto* data = m_spColorData.m_pObject;
    if (!data)
        return;
    if (!data->m_uiNumKeys) {
        SetColorValue(NiInterpolator::INVALID_COLOR);
        return;
    }

    const auto* colors = reinterpret_cast<const unsigned char*>(data->m_pkKeys) + offsetof(TrackColorKey, color);
    NiColorA first;
    std::memcpy(&first, colors, sizeof(first));
    if (data->m_uiNumKeys > 1) {
        if (data->m_eType != NiAnimationKey::LINKEY && data->m_eType != NiAnimationKey::STEPKEY)
            return;
        for (unsigned i = 1; i < data->m_uiNumKeys; ++i) {
            NiColorA value;
            std::memcpy(&value, colors + i * data->m_ucKeySize, sizeof(value));
            if (value != first)
                return;
        }
    }
    SetColorValue(first);
}

// @fnv 0x00a3bef0
NiInterpolator* NiColorInterpolator::CloneForTimeRange(float begin, float end)
{
    auto* copy = static_cast<NiColorInterpolator*>(NiInterpolator::CloneForTimeRange(begin, end));
    if (m_spColorData.m_pObject)
    {
        NiPointer<NiColorData> clipped;
        m_spColorData->GetSequenceData(begin, end, clipped);
        copy->m_spColorData = clipped;
        copy->m_uiLastIdx = 0;
    }
    return copy;
}

// @fnv 0x00a3c0a0
void NiColorInterpolator::CopyMembers(NiColorInterpolator* dest, CloningProcess& cloning)
{
    NiObject::CopyMemberData(dest, cloning);
    dest->m_kColorValue = m_kColorValue;
    dest->m_spColorData = m_spColorData;
    dest->m_uiLastIdx = m_uiLastIdx;
}

// @fnv 0x00a3c1f0
NiObject* NiColorInterpolator::MakeClone(CloningProcess& cloning)
{
    auto* dest = static_cast<NiColorInterpolator*>(CreateObject());
    CopyMembers(dest, cloning);
    return dest;
}

// @fnv 0x00a3c190
bool NiColorInterpolator::IsEqual(NiObject* object) const
{
    if (!NiKeyBasedInterpolator::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiColorInterpolator*>(object);
    if (m_kColorValue != other->m_kColorValue)
        return false;

    auto* otherData = other->m_spColorData.m_pObject;
    if (!m_spColorData.m_pObject)
        return !otherData;
    return otherData && m_spColorData->IsEqual(otherData);
}

// @fnv 0x00a3c270
void NiColorInterpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiKeyBasedInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, m_kColorValue.GetViewerString("m_kColorValue"));
    AppendViewerString(*strings, NiGetViewerString_00a7d5a0("m_spColorData", m_spColorData.m_pObject));
}
