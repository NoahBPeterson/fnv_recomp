// PC table 01099D3C. The compiler emits the deleting destructor at A51AF0;
// the spline base owns the references to the data and basis.
#include "../../../../include/NiBSplineColorInterpolator.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiTrackStream.h"
#include "../../../../include/NiViewerStrings.h"

// @fnv 0x00a51c60
NiObject* __cdecl NiBSplineColorInterpolator::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiBSplineColorInterpolator));
    return storage ? new (storage) NiBSplineColorInterpolator() : nullptr;
}

// @fnv 0x00a51aa0
const NiRTTI* NiBSplineColorInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a51bf0
NiObject* NiBSplineColorInterpolator::MakeClone(CloningProcess& cloning)
{
    auto* dest = static_cast<NiBSplineColorInterpolator*>(CreateObject());
    CopyMembers(dest, cloning);
    return dest;
}

// @fnv 0x00a51d30
void NiBSplineColorInterpolator::LoadBinary(NiStream& stream)
{
    NiBSplineInterpolator::LoadBinary(stream);
    m_kColorAValue.LoadBinary(stream);
    NiTrackStream::Read(stream, m_kColorACPHandle);
}

// @fnv 0x00a50b10
bool NiBSplineColorInterpolator::RegisterStreamables(NiStream& stream)
{
    return NiBSplineInterpolator::RegisterStreamables(stream);
}

// @fnv 0x00a51ca0
void NiBSplineColorInterpolator::SaveBinary(NiStream& stream)
{
    NiBSplineInterpolator::SaveBinary(stream);
    m_kColorAValue.SaveBinary(stream);
    NiTrackStream::Write(stream, m_kColorACPHandle);
}

// @fnv 0x00a51cf0
bool NiBSplineColorInterpolator::IsEqual(NiObject* other) const
{
    if (!NiBSplineInterpolator::IsEqual(other))
        return false;
    const auto* rhs = static_cast<const NiBSplineColorInterpolator*>(other);
    return m_kColorAValue.r == rhs->m_kColorAValue.r &&
           m_kColorAValue.g == rhs->m_kColorAValue.g &&
           m_kColorAValue.b == rhs->m_kColorAValue.b &&
           m_kColorAValue.a == rhs->m_kColorAValue.a &&
           m_kColorACPHandle == rhs->m_kColorACPHandle;
}

// @fnv 0x00a51d80
void NiBSplineColorInterpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiBSplineInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_kColorACPHandle", m_kColorACPHandle));
}

// @fnv 0x00a51b10
bool NiBSplineColorInterpolator::UpdateColorA(float time, NiObjectNET*, NiColorA& value)
{
    if (m_fLastTime == time)
    {
        value = m_kColorAValue;
        return true;
    }

    if (m_kColorACPHandle != 0xffff)
    {
        const float ratio = (time - m_fStartTime) / (m_fEndTime - m_fStartTime);
        float sample[4];
        m_spData.m_pObject->CalculateSplineValue(ratio, sample, 4, m_spBasisData.m_pObject, m_kColorACPHandle);
        m_kColorAValue.r = sample[0];
        m_kColorAValue.g = sample[1];
        m_kColorAValue.b = sample[2];
        m_kColorAValue.a = sample[3];
    }
    value = m_kColorAValue;
    m_fLastTime = time;
    return true;
}

// Shared PC returns B606E0 and B6F470.
bool NiBSplineColorInterpolator::IsColorAValueSupported() const
{
    return true;
}

unsigned short NiBSplineColorInterpolator::GetChannelCount() const
{
    return 1;
}

// @fnv 0x00a51a00
unsigned int NiBSplineColorInterpolator::GetDimension(unsigned short channel) const
{
    return channel == 0 ? 4 : 0;
}

// @fnv 0x00a50a40
unsigned int NiBSplineColorInterpolator::GetDegree(unsigned short channel) const
{
    return channel == 0 ? 3 : 0;
}

// @fnv 0x00a50610
bool NiBSplineColorInterpolator::GetChannelPosed(unsigned short channel)
{
    return channel == 0 && vf56(0) == 0;
}

// @fnv 0x00a51a20
unsigned int NiBSplineColorInterpolator::GetChannelHandle(unsigned short channel) const
{
    return channel == 0 ? m_kColorACPHandle : 0xffff;
}

// @fnv 0x00a51a40
void NiBSplineColorInterpolator::SetControlPointHandle(unsigned int handle, unsigned short channel)
{
    if (channel == 0)
        m_kColorACPHandle = handle;
}
