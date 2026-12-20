// Gamebryo NiBSplineCompColorInterpolator.
#include "../../../../include/NiBSplineCompColorInterpolator.h"
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiMemObject.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiViewerStrings.h"
#include <float.h>

// @fnv 0x00a51a60
void NiBSplineColorInterpolator::CopyMembers(NiBSplineColorInterpolator* dest, CloningProcess& cloning)
{
    NiBSplineInterpolator::CopyMembers(dest, cloning);
    dest->m_kColorAValue = m_kColorAValue;
    dest->m_kColorACPHandle = m_kColorACPHandle;
}

// Inlined in the PC factory and clone.
NiBSplineCompColorInterpolator::NiBSplineCompColorInterpolator()
{
    m_afCompScalars[0] = FLT_MAX;
    m_afCompScalars[1] = FLT_MAX;
}

// @fnv 0x00a518f0
NiObject* __cdecl NiBSplineCompColorInterpolator::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiBSplineCompColorInterpolator));
    return storage ? new (storage) NiBSplineCompColorInterpolator() : nullptr;
}

// @fnv 0x00a51770
const NiRTTI* NiBSplineCompColorInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a51780 is the compiler-generated scalar deleting destructor.

// @fnv 0x00a51890
NiObject* NiBSplineCompColorInterpolator::MakeClone(CloningProcess& cloning)
{
    auto* dest = static_cast<NiBSplineCompColorInterpolator*>(CreateObject());
    NiBSplineColorInterpolator::CopyMembers(dest, cloning);
    dest->m_afCompScalars[0] = m_afCompScalars[0];
    dest->m_afCompScalars[1] = m_afCompScalars[1];
    return dest;
}

// @fnv 0x00a51730
bool NiBSplineCompColorInterpolator::IsEqual(NiObject* other) const
{
    if (!NiBSplineColorInterpolator::IsEqual(other))
        return false;
    const auto* rhs = static_cast<const NiBSplineCompColorInterpolator*>(other);
    return m_afCompScalars[0] == rhs->m_afCompScalars[0] && m_afCompScalars[1] == rhs->m_afCompScalars[1];
}

// @fnv 0x00a51930
void NiBSplineCompColorInterpolator::LoadBinary(NiStream& stream)
{
    NiBSplineColorInterpolator::LoadBinary(stream);
    auto* input = stream.m_pkIstr;
    unsigned int width = sizeof(float);
    const unsigned int bytes = input->m_pfnRead(input, m_afCompScalars, sizeof(m_afCompScalars), &width, 1);
    input->m_uiAbsoluteCurrentPos += bytes;
}

// @fnv 0x00a51210
bool NiBSplineCompColorInterpolator::RegisterStreamables(NiStream& stream)
{
    return NiBSplineColorInterpolator::RegisterStreamables(stream);
}

// @fnv 0x00a51970
void NiBSplineCompColorInterpolator::SaveBinary(NiStream& stream)
{
    NiBSplineColorInterpolator::SaveBinary(stream);
    auto* output = stream.m_pkOstr;
    unsigned int width = sizeof(float);
    const unsigned int bytes = output->m_pfnWrite(output, m_afCompScalars, sizeof(m_afCompScalars), &width, 1);
    output->m_uiAbsoluteCurrentPos += bytes;
}

// @fnv 0x00a519b0
void NiBSplineCompColorInterpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiBSplineColorInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
}

// PC slot 60: shared true return at 00B606E0.
bool NiBSplineCompColorInterpolator::IsCompressed() const
{
    return true;
}

// @fnv 0x00a517a0
bool NiBSplineCompColorInterpolator::UpdateColorA(float time, NiObjectNET*, NiColorA& value)
{
    if (m_fLastTime == time)
    {
        value = m_kColorAValue;
        return true;
    }
    if (m_kColorACPHandle != 0xffff)
    {
        const float ratio = (time - m_fStartTime) / (m_fEndTime - m_fStartTime);
        float samples[4];
        m_spData.m_pObject->CalculateSplineValue(ratio, samples, 4, m_spBasisData.m_pObject,
            m_kColorACPHandle, m_afCompScalars[0], m_afCompScalars[1]);
        m_kColorAValue.r = samples[0];
        m_kColorAValue.g = samples[1];
        m_kColorAValue.b = samples[2];
        m_kColorAValue.a = samples[3];
    }
    value = m_kColorAValue;
    m_fLastTime = time;
    return true;
}
