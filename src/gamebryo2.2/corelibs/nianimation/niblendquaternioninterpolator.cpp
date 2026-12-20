// Gamebryo NiBlendQuaternionInterpolator (PC vtable 0109A3AC).
#include "niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"
#include "../../../../include/NiBlendQuaternionInterpolator.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiViewerStrings.h"

// These operations must inline here to preserve the original blend code.
inline NiQuaternion::NiQuaternion()
{}

inline NiQuaternion& NiQuaternion::operator=(const NiQuaternion& src)
{
    m_fW = src.m_fW;
    m_fX = src.m_fX;
    m_fY = src.m_fY;
    m_fZ = src.m_fZ;
    return *this;
}

inline void NiQuaternion::SetValues(float w, float x, float y, float z)
{
    m_fW = w;
    m_fX = x;
    m_fY = y;
    m_fZ = z;
}

inline float NiQuaternion::Dot(const NiQuaternion& p, const NiQuaternion& q)
{
    return p.m_fW * q.m_fW + p.m_fX * q.m_fX +
           p.m_fY * q.m_fY + p.m_fZ * q.m_fZ;
}

const NiRTTI NiBlendQuaternionInterpolator::ms_RTTI("NiBlendQuaternionInterpolator", &NiBlendInterpolator::ms_RTTI);

NiBlendQuaternionInterpolator::NiBlendQuaternionInterpolator(bool managerControlled, float weightThreshold,
                                                           unsigned char arraySize)
    : NiBlendInterpolator(managerControlled, weightThreshold, arraySize),
      m_kQuaternionValue(NiInterpolator::INVALID_QUATERNION)
{}

// Returns whether the given NiInterpolator supports quaternion values.
// @fnv 0x00a55450
// src: XBOX_PDB 0x00a55450
// pdb: NiBlendQuaternionInterpolator::InterpolatorIsCorrectType | NiBlendQuaternionInterpolator.obj | debug, upstream name already matches, high
// pdb params: pkInterpolator
bool NiBlendQuaternionInterpolator::InterpolatorIsCorrectType(NiInterpolator* interpolator)
{
    return interpolator->IsQuaternionValueSupported();
}

// @fnv 0x00a55470
NiObject* __cdecl NiBlendQuaternionInterpolator::CreateObject()
{
    return new NiBlendQuaternionInterpolator();
}

// @fnv 0x00a554c0
void NiBlendQuaternionInterpolator::LoadBinary(NiStream& stream)
{
    NiBlendInterpolator::LoadBinary(stream);
    m_kQuaternionValue.LoadBinary(&stream);
}

// @fnv 0x00a554e0
void NiBlendQuaternionInterpolator::SaveBinary(NiStream& stream)
{
    NiBlendInterpolator::SaveBinary(stream);
    m_kQuaternionValue.SaveBinary(&stream);
}

// @fnv 0x00a55500
const NiRTTI* NiBlendQuaternionInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a55510
NiObject* NiBlendQuaternionInterpolator::MakeClone(CloningProcess& process)
{
    auto* copy = new NiBlendQuaternionInterpolator();
    NiBlendInterpolator::CopyMembers(copy, process);
    copy->m_kQuaternionValue = m_kQuaternionValue;
    return copy;
}

// @fnv 0x00a55590
bool NiBlendQuaternionInterpolator::IsEqual(NiObject* object) const
{
    return NiBlendInterpolator::IsEqual(object) &&
           !(m_kQuaternionValue != static_cast<NiBlendQuaternionInterpolator*>(object)->m_kQuaternionValue);
}

// @fnv 0x00a555c0
// pdb: NiBlendQuaternionInterpolator::StoreSingleValue | NiBlendQuaternionInterpolator.obj | retail, object-file run extension, low
// pdb params: fTime, pkInterpTarget, kValue
bool NiBlendQuaternionInterpolator::UpdateSingle(float time, NiObjectNET* target, NiQuaternion& value)
{
    if (m_uFlags & 1)
        time = m_fSingleTime;
    if (time == INVALID_TIME || !m_pkSingleInterpolator->UpdateQuaternion(time, target, m_kQuaternionValue))
    {
        value = INVALID_QUATERNION;
        m_kQuaternionValue = value;
        return false;
    }
    value = m_kQuaternionValue;
    return true;
}

// @fnv 0x00a556b0
bool NiBlendQuaternionInterpolator::BlendValues(float time, NiObjectNET* target, NiQuaternion& value)
{
    m_kQuaternionValue.SetValues(0.f, 0.f, 0.f, 0.f);
    float total = 0.f;
    bool modified = false;
    for (unsigned i = 0; i < m_ucArraySize; ++i)
    {
        const auto& item = m_pkInterpArray[i];
        auto* child = item.m_spControllerInterpolator.m_pObject;
        if (!child || !(item.m_fNormalizedWeight > 0.f))
            continue;
        const float when = (m_uFlags & 1) ? item.m_fLastEvaluationTime : time;
        NiQuaternion sample;
        if (when == INVALID_TIME || !child->UpdateQuaternion(when, target, sample))
            continue;

        // Match the accumulated hemisphere, then normalize after *each* child.
        if (total > 0.f && NiQuaternion::Dot(m_kQuaternionValue, sample) < 0.f)
            sample = sample.Negate();
        sample = sample.ScaleFourComponents(m_pkInterpArray[i].m_fNormalizedWeight);
        m_kQuaternionValue = m_kQuaternionValue.ScaleFourComponents(total);
        m_kQuaternionValue = sample + m_kQuaternionValue;
        m_kQuaternionValue.MakeUnitLength();
        modified = true;
        total += m_pkInterpArray[i].m_fNormalizedWeight;
    }
    if (!modified)
        m_kQuaternionValue = INVALID_QUATERNION;
    value = m_kQuaternionValue;
    return modified;
}

// @fnv 0x00a55920
bool NiBlendQuaternionInterpolator::UpdateQuaternion(float time, NiObjectNET* target, NiQuaternion& value)
{
    bool success = false;
    if (m_ucInterpCount == 1)
        success = UpdateSingle(time, target, value);
    else if (m_ucInterpCount > 1)
    {
        NormalizeWeights();
        success = BlendValues(time, target, value);
    }
    m_fLastTime = time;
    return success;
}

// @fnv 0x00a55980
void NiBlendQuaternionInterpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiBlendInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    char prefix[] = "m_kQuaternionValue";
    AppendViewerString(*strings, m_kQuaternionValue.GetViewerString(prefix));
}
