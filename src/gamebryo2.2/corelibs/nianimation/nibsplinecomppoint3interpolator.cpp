// Gamebryo NiBSplineCompPoint3Interpolator.
#include "../../../../include/NiBSplineCompPoint3Interpolator.h"
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiMemObject.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiViewerStrings.h"
#include <float.h>

// Inlined in the PC factory and clone.
NiBSplineCompPoint3Interpolator::NiBSplineCompPoint3Interpolator()
{
    m_afCompScalars[0] = FLT_MAX;
    m_afCompScalars[1] = FLT_MAX;
}

// @fnv 0x00a513c0
NiObject* __cdecl NiBSplineCompPoint3Interpolator::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiBSplineCompPoint3Interpolator));
    return storage ? new (storage) NiBSplineCompPoint3Interpolator() : nullptr;
}

// @fnv 0x00a51270
const NiRTTI* NiBSplineCompPoint3Interpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a51360
NiObject* NiBSplineCompPoint3Interpolator::MakeClone(CloningProcess& cloning)
{
    auto* dest = static_cast<NiBSplineCompPoint3Interpolator*>(CreateObject());
    NiBSplinePoint3Interpolator::CopyMembers(dest, cloning);
    dest->m_afCompScalars[0] = m_afCompScalars[0];
    dest->m_afCompScalars[1] = m_afCompScalars[1];
    return dest;
}

// @fnv 0x00a51230
bool NiBSplineCompPoint3Interpolator::IsEqual(NiObject* other) const
{
    if (!NiBSplinePoint3Interpolator::IsEqual(other))
        return false;
    const auto* rhs = static_cast<const NiBSplineCompPoint3Interpolator*>(other);
    return m_afCompScalars[0] == rhs->m_afCompScalars[0] && m_afCompScalars[1] == rhs->m_afCompScalars[1];
}

// @fnv 0x00a51400
void NiBSplineCompPoint3Interpolator::LoadBinary(NiStream& stream)
{
    NiBSplinePoint3Interpolator::LoadBinary(stream);
    auto* input = stream.m_pkIstr;
    unsigned int width = sizeof(float);
    const unsigned int bytes = input->m_pfnRead(input, m_afCompScalars, sizeof(m_afCompScalars), &width, 1);
    input->m_uiAbsoluteCurrentPos += bytes;
}

// @fnv 0x00a51440
void NiBSplineCompPoint3Interpolator::SaveBinary(NiStream& stream)
{
    NiBSplinePoint3Interpolator::SaveBinary(stream);
    auto* output = stream.m_pkOstr;
    unsigned int width = sizeof(float);
    const unsigned int bytes = output->m_pfnWrite(output, m_afCompScalars, sizeof(m_afCompScalars), &width, 1);
    output->m_uiAbsoluteCurrentPos += bytes;
}

// @fnv 0x00a51480
void NiBSplineCompPoint3Interpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiBSplinePoint3Interpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
}

// PC slot 60: shared true return at 00B606E0.
bool NiBSplineCompPoint3Interpolator::IsCompressed() const
{
    return true;
}

// @fnv 0x00a51280
bool NiBSplineCompPoint3Interpolator::UpdatePoint3(float time, NiObjectNET*, NiPoint3& value)
{
    if (m_fLastTime == time)
    {
        value = m_kPoint3Value;
        return true;
    }
    if (m_kPoint3CPHandle != 0xffff)
    {
        const float ratio = (time - m_fStartTime) / (m_fEndTime - m_fStartTime);
        float samples[3];
        m_spData.m_pObject->CalculateSplineValue(ratio, samples, 3, m_spBasisData.m_pObject,
            m_kPoint3CPHandle, m_afCompScalars[0], m_afCompScalars[1]);
        m_kPoint3Value.x = samples[0];
        m_kPoint3Value.y = samples[1];
        m_kPoint3Value.z = samples[2];
    }
    value = m_kPoint3Value;
    m_fLastTime = time;
    return true;
}
