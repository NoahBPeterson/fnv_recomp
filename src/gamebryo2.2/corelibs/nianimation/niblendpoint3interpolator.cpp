// Gamebryo NiBlendPoint3Interpolator: cached vector and child blending.

#include "niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"
#include "../../../../include/NiBlendPoint3Interpolator.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiViewerStrings.h"


// @fnv 0x00a55b90
// src: XBOX_RETAIL_PDB 0x00a55b90
// pdb: NiBlendPoint3Interpolator::StoreSingleValue | NiBlendPoint3Interpolator.obj | retail, object-file gap fill, high
// pdb params: fTime, pkInterpTarget, kValue
bool NiBlendPoint3Interpolator::StoreSingleValue(float fTime, NiObjectNET* pkInterpTarget, NiPoint3& kValue)
{
    if (m_uFlags & 1)
        fTime = m_fSingleTime;

    if (fTime == NiBlendInterpolator::INVALID_TIME)
        return false;

    if (m_pkSingleInterpolator->UpdatePoint3(fTime, pkInterpTarget, m_kPoint3Value))
    {
        kValue = m_kPoint3Value;
        return true;
    }

    m_kPoint3Value = NiInterpolator::INVALID_POINT3;
    kValue = m_kPoint3Value;
    return false;
}

// Updates the interpolator: delegates to single or multi-interpolation update based on m_ucInterpCount, stores fTime in m_fLastTime, and returns success.
// @fnv 0x00a55e00
// pdb: NiBlendPoint3Interpolator::Update | NiBlendPoint3Interpolator.obj | retail, upstream name already matches, high
// pdb params: fTime, pkInterpTarget, kValue
// pdb locals: bReturnValue
bool NiBlendPoint3Interpolator::UpdatePoint3(float fTime, NiObjectNET* pkInterpTarget, NiPoint3& kValue)
{
    bool bSuccess = false;
    if (m_ucInterpCount == 1)
        bSuccess = StoreSingleValue(fTime, pkInterpTarget, kValue);
    else if (m_ucInterpCount > 0)
    {
        NormalizeWeights();
        bSuccess = BlendValues(fTime, pkInterpTarget, kValue);
    }
    m_fLastTime = fTime;
    return bSuccess;
}

const NiRTTI NiBlendPoint3Interpolator::ms_RTTI("NiBlendPoint3Interpolator", &NiBlendInterpolator::ms_RTTI);

// @fnv 0x00a55af0
const NiRTTI* NiBlendPoint3Interpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a55ec0
bool NiBlendPoint3Interpolator::IsEqual(NiObject* object) const
{
    return NiBlendInterpolator::IsEqual(object) &&
           m_kPoint3Value == static_cast<NiBlendPoint3Interpolator*>(object)->m_kPoint3Value;
}

// @fnv 0x00a55ef0
void NiBlendPoint3Interpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiBlendInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, m_kPoint3Value.GetViewerString_00a59af0("m_kPoint3Value"));
}

// Calls the virtual function at vtable offset 0xb0 on p and returns its bool result.
// @fnv 0x00a55a60
// src: XBOX_PDB 0x00a55a60
// pdb: NiBlendPoint3Interpolator::InterpolatorIsCorrectType | NiBlendPoint3Interpolator.obj | debug, upstream name already matches, high
// pdb params: pkInterpolator
bool NiBlendPoint3Interpolator::InterpolatorIsCorrectType(NiInterpolator* interpolator)
{
    return interpolator->IsPoint3ValueSupported();
}

// @fnv 0x00a55a80
NiObject* __cdecl NiBlendPoint3Interpolator::CreateObject()
{
    return new NiBlendPoint3Interpolator(false, 0.f, 0);
}

// @fnv 0x00a55ad0
// src: XBOX_PDB 0x00a55ad0
// pdb: NiBlendPoint3Interpolator::SaveBinary | NiBlendPoint3Interpolator.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiBlendPoint3Interpolator::SaveBinary(NiStream& kStream)
{
    NiBlendInterpolator::SaveBinary(kStream);
    m_kPoint3Value.SaveBinary(&kStream);
}

// @fnv 0x00a55b00
NiBlendPoint3Interpolator::~NiBlendPoint3Interpolator() = default;

// @fnv 0x00a55b20
NiObject* NiBlendPoint3Interpolator::MakeClone(CloningProcess& process)
{
    auto* copy = new NiBlendPoint3Interpolator(false, 0.f, 0);
    NiBlendInterpolator::CopyMembers(copy, process);
    copy->m_kPoint3Value = m_kPoint3Value;
    copy->m_bValidValue = m_bValidValue;
    return copy;
}

// @fnv 0x00a55a10
NiBlendPoint3Interpolator::NiBlendPoint3Interpolator(bool managerControlled, float weightThreshold, unsigned char arraySize)
    : NiBlendInterpolator(managerControlled, weightThreshold, arraySize),
      m_kPoint3Value(NiInterpolator::INVALID_POINT3), m_bValidValue(0)
{}

// @fnv 0x00a55e60
// src: GAMEBRYO_LIB 0x00a55e60
// pdb: NiBlendPoint3Interpolator::LoadBinary | NiBlendPoint3Interpolator.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiBlendPoint3Interpolator::LoadBinary(NiStream& kStream)
{
    NiBlendInterpolator::LoadBinary(kStream);
    m_kPoint3Value.LoadBinary(kStream);
    if (m_kPoint3Value.x != NiInterpolator::INVALID_POINT3.x || m_kPoint3Value.y != NiInterpolator::INVALID_POINT3.y ||
        m_kPoint3Value.z != NiInterpolator::INVALID_POINT3.z)
        m_bValidValue = true;
}

// @fnv 0x00a55c30
bool NiBlendPoint3Interpolator::BlendValues(float time, NiObjectNET* target, NiPoint3& value)
{
    float total = 1.f;
    m_bValidValue = 0;
    m_kPoint3Value = NiPoint3::ZERO;
    for (unsigned i = 0; i < m_ucArraySize; ++i)
    {
        const auto& item = m_pkInterpArray[i];
        auto* child = item.m_spControllerInterpolator.m_pObject;
        if (!child || !(item.m_fNormalizedWeight > 0.f))
            continue;
        float when = (m_uFlags & 1) ? item.m_fLastEvaluationTime : time;
        NiPoint3 sample;
        if (when == INVALID_TIME || !child->UpdatePoint3(when, target, sample))
        {
            total -= m_pkInterpArray[i].m_fNormalizedWeight;
            continue;
        }
        sample *= m_pkInterpArray[i].m_fNormalizedWeight;
        m_kPoint3Value += sample;
        m_bValidValue = 1;
    }
    if (m_bValidValue)
    {
        // PC A55DBA rounds the reciprocal once, then multiplies all three components.
        const float inverse = 1.f / total;
        m_kPoint3Value *= inverse;
    }
    else
        m_kPoint3Value = NiInterpolator::INVALID_POINT3;
    value = m_kPoint3Value;
    return m_bValidValue != 0;
}
