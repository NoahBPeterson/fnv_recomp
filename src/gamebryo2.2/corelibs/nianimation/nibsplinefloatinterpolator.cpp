// PC 010997F4. The compiler supplies the deleting destructor at A50B80:
// the only owned references are the two NiPointers in the spline base.
#include "../../../../include/NiBSplineFloatInterpolator.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiTrackStream.h"
#include "../../../../include/NiViewerStrings.h"

// @fnv 0x00a50b70
const NiRTTI* NiBSplineFloatInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a50c20
NiObject* NiBSplineFloatInterpolator::MakeClone(CloningProcess& cloning)
{
    auto* dest = static_cast<NiBSplineFloatInterpolator*>(CreateObject());
    CopyMembers(dest, cloning);
    return dest;
}

// @fnv 0x00a50cd0
void NiBSplineFloatInterpolator::LoadBinary(NiStream& stream)
{
    NiBSplineInterpolator::LoadBinary(stream);
    NiTrackStream::Read(stream, m_fFloatValue);
    NiTrackStream::Read(stream, m_kFloatCPHandle);
}

// @fnv 0x00a50c70
void NiBSplineFloatInterpolator::SaveBinary(NiStream& stream)
{
    NiBSplineInterpolator::SaveBinary(stream);
    NiTrackStream::Write(stream, m_fFloatValue);
    NiTrackStream::Write(stream, m_kFloatCPHandle);
}

// @fnv 0x00a50b30
bool NiBSplineFloatInterpolator::IsEqual(NiObject* other) const
{
    if (!NiBSplineInterpolator::IsEqual(other))
        return false;
    const auto* rhs = static_cast<const NiBSplineFloatInterpolator*>(other);
    return m_fFloatValue == rhs->m_fFloatValue && m_kFloatCPHandle == rhs->m_kFloatCPHandle;
}

// @fnv 0x00a50d30
void NiBSplineFloatInterpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiBSplineInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d550("m_fFloatValue", m_fFloatValue));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_kFloatCPHandle", m_kFloatCPHandle));
}

// @fnv 0x00a50ba0
bool NiBSplineFloatInterpolator::UpdateFloat(float time, NiObjectNET*, float& value)
{
    if (m_fLastTime == time)
    {
        value = m_fFloatValue;
        return true;
    }

    // A missing handle means the stored scalar is already the result.
    if (m_kFloatCPHandle != 0xffff)
    {
        const float ratio = (time - m_fStartTime) / (m_fEndTime - m_fStartTime);
        m_spData.m_pObject->CalculateSplineValue(ratio, &m_fFloatValue, 1,
                                                 m_spBasisData.m_pObject, m_kFloatCPHandle);
    }
    value = m_fFloatValue;
    m_fLastTime = time;
    return true;
}

// Shared PC returns B606E0 and B6F470.
bool NiBSplineFloatInterpolator::IsFloatValueSupported() const
{
    return true;
}

unsigned short NiBSplineFloatInterpolator::GetChannelCount() const
{
    return 1;
}

// @fnv 0x00a50a20
unsigned int NiBSplineFloatInterpolator::GetDimension(unsigned short channel) const
{
    return channel == 0 ? 1 : 0;
}

// A50A40 and A50610 are shared with the other single-channel splines.
unsigned int NiBSplineFloatInterpolator::GetDegree(unsigned short channel) const
{
    return channel == 0 ? 3 : 0;
}

bool NiBSplineFloatInterpolator::GetChannelPosed(unsigned short channel)
{
    return channel == 0 && vf56(0) == 0;
}

// @fnv 0x00a50a60
unsigned int NiBSplineFloatInterpolator::GetChannelHandle(unsigned short channel) const
{
    return channel == 0 ? m_kFloatCPHandle : 0xffff;
}

// @fnv 0x00a50a80
void NiBSplineFloatInterpolator::SetControlPointHandle(unsigned int handle, unsigned short channel)
{
    if (channel == 0)
        m_kFloatCPHandle = handle;
}
