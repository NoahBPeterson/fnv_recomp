// PC table 010996DC. The compiler emits the deleting destructor at A506F0;
// the spline base owns the references to the data and basis.
#include "../../../../include/NiBSplinePoint3Interpolator.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiTrackStream.h"
#include "../../../../include/NiViewerStrings.h"

// @fnv 0x00a506c0
// The PC does not initialize the point until it is loaded or sampled.
NiBSplinePoint3Interpolator::NiBSplinePoint3Interpolator(NiBSplineData* data, unsigned handle, NiBSplineBasisData* basis)
    : NiBSplineInterpolator(data, basis), m_kPoint3CPHandle(handle)
{
}

// @fnv 0x00a50840
NiObject* __cdecl NiBSplinePoint3Interpolator::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiBSplinePoint3Interpolator));
    return storage ? new (storage) NiBSplinePoint3Interpolator() : nullptr;
}

// @fnv 0x00a506b0
const NiRTTI* NiBSplinePoint3Interpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a50680
void NiBSplinePoint3Interpolator::CopyMembers(NiBSplinePoint3Interpolator* dest, CloningProcess& cloning)
{
    NiBSplineInterpolator::CopyMembers(dest, cloning);
    dest->m_kPoint3Value = m_kPoint3Value;
    dest->m_kPoint3CPHandle = m_kPoint3CPHandle;
}

// @fnv 0x00a507e0
NiObject* NiBSplinePoint3Interpolator::MakeClone(CloningProcess& cloning)
{
    auto* dest = static_cast<NiBSplinePoint3Interpolator*>(CreateObject());
    CopyMembers(dest, cloning);
    return dest;
}

// @fnv 0x00a50910
void NiBSplinePoint3Interpolator::LoadBinary(NiStream& stream)
{
    NiBSplineInterpolator::LoadBinary(stream);
    m_kPoint3Value.LoadBinary(stream);
    NiTrackStream::Read(stream, m_kPoint3CPHandle);
}

// @fnv 0x00a50880
void NiBSplinePoint3Interpolator::SaveBinary(NiStream& stream)
{
    NiBSplineInterpolator::SaveBinary(stream);
    m_kPoint3Value.SaveBinary(&stream);
    NiTrackStream::Write(stream, m_kPoint3CPHandle);
}

// @fnv 0x00a508d0
bool NiBSplinePoint3Interpolator::IsEqual(NiObject* other) const
{
    if (!NiBSplineInterpolator::IsEqual(other))
        return false;
    const auto* rhs = static_cast<const NiBSplinePoint3Interpolator*>(other);
    return m_kPoint3Value.x == rhs->m_kPoint3Value.x &&
           m_kPoint3Value.y == rhs->m_kPoint3Value.y &&
           m_kPoint3Value.z == rhs->m_kPoint3Value.z &&
           m_kPoint3CPHandle == rhs->m_kPoint3CPHandle;
}

// @fnv 0x00a50960
void NiBSplinePoint3Interpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiBSplineInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_kPoint3CPHandle", m_kPoint3CPHandle));
}

// @fnv 0x00a50710
bool NiBSplinePoint3Interpolator::UpdatePoint3(float time, NiObjectNET*, NiPoint3& value)
{
    if (m_fLastTime == time)
    {
        value = m_kPoint3Value;
        return true;
    }

    if (m_kPoint3CPHandle != 0xffff)
    {
        const float ratio = (time - m_fStartTime) / (m_fEndTime - m_fStartTime);
        float sample[3];
        m_spData.m_pObject->CalculateSplineValue(ratio, sample, 3, m_spBasisData.m_pObject, m_kPoint3CPHandle);
        m_kPoint3Value.x = sample[0];
        m_kPoint3Value.y = sample[1];
        m_kPoint3Value.z = sample[2];
    }
    value = m_kPoint3Value;
    m_fLastTime = time;
    return true;
}

// Shared PC returns B606E0 and B6F470.
bool NiBSplinePoint3Interpolator::IsPoint3ValueSupported() const
{
    return true;
}

unsigned short NiBSplinePoint3Interpolator::GetChannelCount() const
{
    return 1;
}

// Both dimension and degree use A50A40 for this single cubic XYZ channel.
unsigned int NiBSplinePoint3Interpolator::GetDimension(unsigned short channel) const
{
    return channel == 0 ? 3 : 0;
}

unsigned int NiBSplinePoint3Interpolator::GetDegree(unsigned short channel) const
{
    return channel == 0 ? 3 : 0;
}

// A50610 is shared with the float and color splines.
bool NiBSplinePoint3Interpolator::GetChannelPosed(unsigned short channel)
{
    return channel == 0 && vf56(0) == 0;
}

// @fnv 0x00a50640
unsigned int NiBSplinePoint3Interpolator::GetChannelHandle(unsigned short channel) const
{
    return channel == 0 ? m_kPoint3CPHandle : 0xffff;
}

// @fnv 0x00a50660
void NiBSplinePoint3Interpolator::SetControlPointHandle(unsigned int handle, unsigned short channel)
{
    if (channel == 0)
        m_kPoint3CPHandle = handle;
}
