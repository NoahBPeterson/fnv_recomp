// Gamebryo NiBSplineCompTransformInterpolator, including the shared transform constructor and copy.
#include "../../../../include/NiBSplineCompTransformInterpolator.h"
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiMemObject.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiViewerStrings.h"
#include <float.h>
#include <string.h>

// @fnv 0x00a4fff0
NiBSplineTransformInterpolator::NiBSplineTransformInterpolator(
    NiBSplineData* data, unsigned int trans, unsigned int rot, unsigned int scale, NiBSplineBasisData* basis)
    : NiBSplineInterpolator(data, basis), m_kTransformValue(),
      m_kTransCPHandle(trans), m_kRotCPHandle(rot), m_kScaleCPHandle(scale)
{
}

// @fnv 0x00a4fec0
void NiBSplineTransformInterpolator::CopyMembers(NiBSplineTransformInterpolator* destination, CloningProcess& cloning)
{
    NiBSplineInterpolator::CopyMembers(destination, cloning);
    destination->m_kTransformValue = m_kTransformValue;
    destination->m_kTransCPHandle = m_kTransCPHandle;
    destination->m_kRotCPHandle = m_kRotCPHandle;
    destination->m_kScaleCPHandle = m_kScaleCPHandle;
}

// Inlined into the PC factory and clone. The three offset/half-range pairs
// start at positive FLT_MAX, unlike the invalid transform components.
NiBSplineCompTransformInterpolator::NiBSplineCompTransformInterpolator()
{
    for (float& scalar : m_afCompScalars)
        scalar = FLT_MAX;
}

// @fnv 0x00a50f00
NiObject* __cdecl NiBSplineCompTransformInterpolator::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiBSplineCompTransformInterpolator));
    return storage ? new (storage) NiBSplineCompTransformInterpolator() : nullptr;
}

// @fnv 0x00a50e40
const NiRTTI* NiBSplineCompTransformInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a50e50 is the compiler-generated scalar deleting destructor.

// @fnv 0x00a50e70
NiObject* NiBSplineCompTransformInterpolator::MakeClone(CloningProcess& cloning)
{
    auto* destination = static_cast<NiBSplineCompTransformInterpolator*>(CreateObject());
    NiBSplineTransformInterpolator::CopyMembers(destination, cloning);
    memcpy(destination->m_afCompScalars, m_afCompScalars, sizeof(m_afCompScalars));
    return destination;
}

// @fnv 0x00a50e00
bool NiBSplineCompTransformInterpolator::IsEqual(NiObject* other) const
{
    if (!NiBSplineTransformInterpolator::IsEqual(other))
        return false;
    const auto* transform = static_cast<const NiBSplineCompTransformInterpolator*>(other);
    for (unsigned int i = 0; i < 6; ++i)
        if (m_afCompScalars[i] != transform->m_afCompScalars[i])
            return false;
    return true;
}

// @fnv 0x00a51140
void NiBSplineCompTransformInterpolator::LoadBinary(NiStream& stream)
{
    NiBSplineTransformInterpolator::LoadBinary(stream);
    auto* input = stream.m_pkIstr;
    unsigned int width = sizeof(float);
    const unsigned int bytes = input->m_pfnRead(input, m_afCompScalars, sizeof(m_afCompScalars), &width, 1);
    input->m_uiAbsoluteCurrentPos += bytes;
}

// @fnv 0x00a51180
void NiBSplineCompTransformInterpolator::SaveBinary(NiStream& stream)
{
    NiBSplineTransformInterpolator::SaveBinary(stream);
    auto* output = stream.m_pkOstr;
    unsigned int width = sizeof(float);
    const unsigned int bytes = output->m_pfnWrite(output, m_afCompScalars, sizeof(m_afCompScalars), &width, 1);
    output->m_uiAbsoluteCurrentPos += bytes;
}

// @fnv 0x00a511c0
void NiBSplineCompTransformInterpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiBSplineTransformInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
}

// PC slot 60: shared true return at 00B606E0.
bool NiBSplineCompTransformInterpolator::IsCompressed() const
{
    return true;
}

// @fnv 0x00a50f60
bool NiBSplineCompTransformInterpolator::UpdateTransform(float time, NiObjectNET*, NiQuatTransform& value)
{
    const bool cached = m_fLastTime == time;
    if (!cached)
    {
        const float ratio = (time - m_fStartTime) / (m_fEndTime - m_fStartTime);
        float values[4];
        if (m_kTransCPHandle != 0xffff)
        {
            m_spData.m_pObject->CalculateSplineValue(ratio, values, 3, m_spBasisData.m_pObject,
                m_kTransCPHandle, m_afCompScalars[0], m_afCompScalars[1]);
            m_kTransformValue.m_kTranslate = values[0];
            m_kTransformValue.y = values[1];
            m_kTransformValue.z = values[2];
        }
        if (m_kRotCPHandle != 0xffff)
        {
            m_spData.m_pObject->CalculateSplineValue(ratio, values, 4, m_spBasisData.m_pObject,
                m_kRotCPHandle, m_afCompScalars[2], m_afCompScalars[3]);
            NiQuaternion rotation(values[0], values[1], values[2], values[3]);
            rotation.FastNormalize();
            m_kTransformValue.m_kRotate = rotation.m_fW;
            m_kTransformValue.qy = rotation.m_fX;
            m_kTransformValue.qz = rotation.m_fY;
            m_kTransformValue.qw = rotation.m_fZ;
        }
        if (m_kScaleCPHandle != 0xffff)
        {
            m_spData.m_pObject->CalculateSplineValue(ratio, values, 1, m_spBasisData.m_pObject,
                m_kScaleCPHandle, m_afCompScalars[4], m_afCompScalars[5]);
            m_kTransformValue.m_fScale = values[0];
        }
    }

    // The PC copies even an invalid transform, but only caches a successful time.
    if (&value != &m_kTransformValue)
        value = m_kTransformValue;
    if (m_kTransformValue.IsInvalid())
        return false;
    if (!cached)
        m_fLastTime = time;
    return true;
}
