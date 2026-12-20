// PC vtable 0109881C; the data reference is a single retained pointer at +18.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiPoint3Interpolator.h"
#include "NiPosData.h"
#undef FNV64_NIPOINTER_INLINE_BODIES
#include "NiRefObject_inline.h"
#include "NiRTTI.h"
#include "NiStream.h"
#include "NiViewerStrings.h"
#include "nipoint3interpolator_unit.h"
#include <new>

// @fnv 0x00a495f0
NiPoint3Interpolator::NiPoint3Interpolator(NiPosData* data) throw()
    : m_kValue(NiInterpolator::INVALID_POINT3), m_spPosData(data), m_uiLastKeyIndex(0)
{
}

// @fnv 0x00a49650
NiPoint3Interpolator::NiPoint3Interpolator(NiPoint3 value) throw()
    : m_kValue(value), m_spPosData(), m_uiLastKeyIndex(0)
{
}

// @fnv 0x00a49ae0
NiPoint3Interpolator::~NiPoint3Interpolator() = default;

// @fnv 0x00a49640
const NiRTTI* NiPoint3Interpolator::GetRTTI() const
{
    return &ms_RTTI;
}

bool NiPoint3Interpolator::IsPoint3ValueSupported() const
{
    return true;
}

// @fnv 0x00a49870
bool NiPoint3Interpolator::UpdatePoint3(float time, NiObjectNET*, NiPoint3& value)
{
    const NiPoint3& invalid = NiInterpolator::INVALID_POINT3;
    if (m_fLastTime == time)
    {
        // Unlike a failed fresh sample, a cache hit always writes the output.
        value = m_kValue;
        return value.x != invalid.x || value.y != invalid.y || value.z != invalid.z;
    }

    auto* data = m_spPosData.m_pObject;
    if (data && data->m_uiNumKeys)
        m_kValue = PositionKeyInterpolator::InterpolatePosition(
            time, data->m_pkKeys, data->m_eType, data->m_uiNumKeys, m_uiLastKeyIndex, data->m_ucKeySize);
    if (m_kValue.x == invalid.x && m_kValue.y == invalid.y && m_kValue.z == invalid.z)
        return false;
    value = m_kValue;
    m_fLastTime = time;
    return true;
}

unsigned short NiPoint3Interpolator::GetKeyChannelCount() const
{
    return 1;
}

// @fnv 0x00a49410
unsigned int NiPoint3Interpolator::GetColorKeyCount(unsigned short) const
{
    return m_spPosData.m_pObject ? m_spPosData->m_uiNumKeys : 0;
}

// @fnv 0x00a49420
NiAnimationKey::KeyType NiPoint3Interpolator::GetKeyType(unsigned short) const
{
    return m_spPosData.m_pObject ? m_spPosData->m_eType : NiAnimationKey::NOINTERP;
}

NiAnimationKey::KeyContent NiPoint3Interpolator::GetKeyContent(unsigned short) const
{
    return NiAnimationKey::POSKEY;
}

// @fnv 0x00a49430
NiAnimationKey* NiPoint3Interpolator::GetChannelKeys(unsigned short) const
{
    return m_spPosData.m_pObject ? reinterpret_cast<NiAnimationKey*>(m_spPosData->m_pkKeys) : nullptr;
}

// @fnv 0x00a49440
unsigned char NiPoint3Interpolator::GetColorKeySize(unsigned short) const
{
    return m_spPosData.m_pObject ? m_spPosData->m_ucKeySize : 0;
}

// @fnv 0x00a49460
// src: GAMEBRYO_LIB 0x00a49460
// pdb: NiPoint3Interpolator::GetChannelPosed | NiPoint3Interpolator.obj | debug, upstream name already matches, high
// pdb params: usChannel
bool NiPoint3Interpolator::GetChannelPosed(unsigned short) const
{
    if (m_spPosData.m_pObject)
        return false;
    const NiPoint3& value = m_kValue;
    const NiPoint3& invalid = NiInterpolator::INVALID_POINT3;
    return value.x != invalid.x || value.y != invalid.y || value.z != invalid.z;
}

// @fnv 0x00a494b0
void NiPoint3Interpolator::SetPoseValue(NiPoint3 value)
{
    m_spPosData = nullptr;
    m_kValue = value;
}

// @fnv 0x00a49500
void NiPoint3Interpolator::SetActiveTimeRange(float begin, float end)
{
    if (m_spPosData.m_pObject)
        m_spPosData->GuaranteeKeysAtStartAndEnd(begin, end);
}

// @fnv 0x00a495c0
void NiPoint3Interpolator::SaveBinary(NiStream& stream)
{
    NiKeyBasedInterpolator::SaveBinary(stream);
    m_kValue.SaveBinary(&stream);
    stream.SaveLinkID(m_spPosData.m_pObject);
}

// @fnv 0x00a49a30
NiObject* __cdecl NiPoint3Interpolator::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiPoint3Interpolator));
    return storage ? new (storage) NiPoint3Interpolator : nullptr;
}

// @fnv 0x00a49530
void NiPoint3Interpolator::LoadBinary(NiStream& stream)
{
    NiKeyBasedInterpolator::LoadBinary(stream);
    m_kValue.LoadBinary(stream);
    m_spPosData = static_cast<NiPosData*>(stream.DeserializeObject());
}

// PC A43330: LoadBinary has already consumed the data link.
void NiPoint3Interpolator::LinkObject(NiStream& stream)
{
    NiKeyBasedInterpolator::LinkObject(stream);
}

// @fnv 0x00a49590
bool NiPoint3Interpolator::RegisterStreamables(NiStream& stream)
{
    if (!NiKeyBasedInterpolator::RegisterStreamables(stream))
        return false;
    if (m_spPosData.m_pObject)
        m_spPosData->RegisterStreamables(stream);
    return true;
}

// @fnv 0x00a49690
void NiPoint3Interpolator::Collapse()
{
    const auto* data = m_spPosData.m_pObject;
    if (!data)
        return;
    if (!data->m_uiNumKeys) {
        SetPoseValue(NiInterpolator::INVALID_POINT3);
        return;
    }

    // The position prefix is shared, but key strides differ between formats.
    const NiPoint3 first = data->m_pkKeys->GetPos();
    if (data->m_uiNumKeys > 1) {
        if (data->m_eType != NiAnimationKey::LINKEY && data->m_eType != NiAnimationKey::STEPKEY)
            return;
        for (unsigned i = 1; i < data->m_uiNumKeys; ++i) {
            const auto& value = data->m_pkKeys->GetKeyAtIndex(i, data->m_ucKeySize)->GetPos();
            if (value.x != first.x || value.y != first.y || value.z != first.z)
                return;
        }
    }
    SetPoseValue(first);
}

// @fnv 0x00a497b0
NiInterpolator* NiPoint3Interpolator::CloneForTimeRange(float begin, float end)
{
    auto* copy = static_cast<NiPoint3Interpolator*>(NiInterpolator::CloneForTimeRange(begin, end));
    if (m_spPosData.m_pObject)
    {
        NiPointer<NiPosData> clipped;
        m_spPosData->GetSequenceData(begin, end, clipped);
        copy->m_spPosData = clipped;
        copy->m_uiLastKeyIndex = 0;
    }
    return copy;
}

// @fnv 0x00a499a0
void NiPoint3Interpolator::CopyMembers(NiPoint3Interpolator* dest, CloningProcess& cloning)
{
    NiObject::CopyMemberData(dest, cloning);
    dest->m_kValue = m_kValue;
    dest->m_spPosData = m_spPosData;
    dest->m_uiLastKeyIndex = m_uiLastKeyIndex;
}

// @fnv 0x00a49b30
NiObject* NiPoint3Interpolator::MakeClone(CloningProcess& cloning)
{
    auto* dest = static_cast<NiPoint3Interpolator*>(CreateObject());
    CopyMembers(dest, cloning);
    return dest;
}

// @fnv 0x00a49a80
bool NiPoint3Interpolator::IsEqual(NiObject* object) const
{
    if (!NiKeyBasedInterpolator::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiPoint3Interpolator*>(object);
    if (m_kValue.x != other->m_kValue.x || m_kValue.y != other->m_kValue.y || m_kValue.z != other->m_kValue.z)
        return false;

    auto* otherData = other->m_spPosData.m_pObject;
    if (!m_spPosData.m_pObject)
        return !otherData;
    return otherData && m_spPosData->IsEqual(otherData);
}

// @fnv 0x00a49bb0
void NiPoint3Interpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiKeyBasedInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, m_kValue.GetViewerString_00a59af0("m_kPoint3Value"));
    AppendViewerString(*strings, NiGetViewerString_00a7d5a0("m_spPoint3Data", m_spPosData.m_pObject));
}
