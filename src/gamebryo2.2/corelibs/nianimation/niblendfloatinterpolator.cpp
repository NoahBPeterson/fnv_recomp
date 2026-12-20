// gamebryo2.2/corelibs/nianimation/niblendfloatinterpolator.cpp: float blending (12 functions)

#include "NiRefObject_inline.h"

#include "../../../../include/BSStreamHeader.h"
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiBlendFloatInterpolator.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiBlendInterpolator.h"
#include "../../../../include/NiInterpolator.h"
#include "../../../../include/NiStream.h"
#include "niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"


// Updates the blend interpolator for the given time and target, delegating to single or multi-interpolator update paths and storing the last time.
// @fnv 0x00a40810
// pdb: NiBlendFloatInterpolator::Update | NiBlendFloatInterpolator.obj | retail, upstream name already matches, high
// pdb params: fTime, pkInterpTarget, fValue
// pdb locals: bReturnValue
bool NiBlendFloatInterpolator::UpdateFloat(float fTime, NiObjectNET* pkInterpTarget, float& fValue)
{
    bool result = false;
    if (m_ucInterpCount == 1)
        result = StoreSingleValue(fTime, pkInterpTarget, fValue);
    else if (m_ucInterpCount > 0)
    {
        NiBlendInterpolator::NormalizeWeights();
        result = BlendValues(fTime, pkInterpTarget, fValue);
    }
    m_fLastTime = fTime;
    return result;
}

__forceinline void ReadFloat(NiBinaryStream* input, float* value)
{
    unsigned int size = 4;
    input->m_uiAbsoluteCurrentPos += input->m_pfnRead(input, value, 4, &size, 1);
}
// Calls the base NiBlendInterpolator::LoadBinary, then reads a float from the stream into m_fFloatValue.
// @fnv 0x00a40870
// pdb: NiBlendFloatInterpolator::LoadBinary | NiBlendFloatInterpolator.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiBlendFloatInterpolator::LoadBinary(NiStream& kStream)
{
    NiBlendInterpolator::LoadBinary(kStream);
    ReadFloat(kStream.m_pkIstr, &m_fFloatValue);
}

// @fnv 0x00a40640
// pdb: NiBlendFloatInterpolator::StoreSingleValue | NiBlendFloatInterpolator.obj | retail, object-file run extension, high
// pdb params: fTime, pkInterpTarget, fValue
bool NiBlendFloatInterpolator::StoreSingleValue(float fTime, NiObjectNET* pkInterpTarget, float& fValue)
{
    if (m_uFlags & 1)
        fTime = m_fSingleTime;
    if (fTime == NiBlendInterpolator::INVALID_TIME)
        return false;
    if (m_pkSingleInterpolator->UpdateFloat(fTime, pkInterpTarget, m_fFloatValue))
    {
        fValue = m_fFloatValue;
        return true;
    }
    m_fFloatValue = NiInterpolator::INVALID_FLOAT;
    fValue = NiInterpolator::INVALID_FLOAT;
    return false;
}

// Blends weighted float values from the interpolator array into m_fFloatValue, normalizing by total weight, and writes the result to value.
// @fnv 0x00a406c0
// pdb: NiBlendFloatInterpolator::BlendValues | NiBlendFloatInterpolator.obj | retail, object-file run extension, high
// pdb params: fTime, pkInterpTarget, fValue
// pdb locals: bModifiedValue, fTotalNormalizedWeight, uc, pkInterpolator, fUpdateTime, bSuccess
bool NiBlendFloatInterpolator::BlendValues(float fTime, NiObjectNET* pkInterpTarget, float& fValue)
{
    m_fFloatValue = 0.0f;
    bool valid = false;
    float totalWeight = 1.0f;
    float currentValue;
    for (unsigned char i = 0; i < m_ucArraySize; ++i)
    {
        NiInterpolator* interpolator = m_pkInterpArray[i].m_spControllerInterpolator.m_pObject;
        if (interpolator && m_pkInterpArray[i].m_fNormalizedWeight > 0.0f)
        {
            NiBlendInterpolator__InterpArrayItem& item = m_pkInterpArray[i];
            const float updateTime = (m_uFlags & 1) ? item.m_fLastEvaluationTime : fTime;
            if (updateTime == NiBlendInterpolator::INVALID_TIME)
                totalWeight -= item.m_fNormalizedWeight;
            else if (interpolator->UpdateFloat(updateTime, pkInterpTarget, currentValue))
            {
                valid = true;
                m_fFloatValue += m_pkInterpArray[i].m_fNormalizedWeight * currentValue;
            }
            else
                totalWeight -= m_pkInterpArray[i].m_fNormalizedWeight;
        }
    }
    m_fFloatValue /= totalWeight;
    if (!valid)
    {
        fValue = NiInterpolator::INVALID_FLOAT;
        m_fFloatValue = NiInterpolator::INVALID_FLOAT;
        return false;
    }
    fValue = m_fFloatValue;
    return true;
}

// Returns whether the source interpolator supports float values.
// @fnv 0x00a40560
bool NiBlendFloatInterpolator::InterpolatorIsCorrectType(NiInterpolator* interpolator)
{
    return interpolator->IsFloatValueSupported();
}

// Constructs the blend interpolator and initializes its float value.
// @fnv 0x00a40520
// pdb: NiBlendFloatInterpolator::NiBlendFloatInterpolator | NiBlendFloatInterpolator.obj | retail, upstream name already matches, high
// pdb params: bManagerControlled, fWeightThreshold, ucArraySize
NiBlendFloatInterpolator::NiBlendFloatInterpolator(bool bManagerControlled, float fWeightThreshold, unsigned char ucArraySize)
    : NiBlendInterpolator(bManagerControlled, fWeightThreshold, ucArraySize)
{
    m_fFloatValue = NiInterpolator::INVALID_FLOAT;
}

// @fnv 0x00a40580
NiObject* __cdecl NiBlendFloatInterpolator::CreateObject()
{
    return new NiBlendFloatInterpolator(false, 0.f, 0);
}

// @fnv 0x00a405b0
bool NiBlendFloatInterpolator::IsEqual(NiObject* object) const
{
    return NiBlendInterpolator::IsEqual(object) &&
           m_fFloatValue == static_cast<NiBlendFloatInterpolator*>(object)->m_fFloatValue;
}

// @fnv 0x00fb4cd0
const NiRTTI NiBlendFloatInterpolator::ms_RTTI("NiBlendFloatInterpolator", &NiBlendInterpolator::ms_RTTI);

// @fnv 0x00a405e0
const NiRTTI* NiBlendFloatInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a408b0
// pdb: NiBlendFloatInterpolator::SaveBinary | NiBlendFloatInterpolator.obj | retail, object-file gap fill, high
// pdb params: kStream
void NiBlendFloatInterpolator::SaveBinary(NiStream& stream)
{
    NiBlendInterpolator::SaveBinary(stream);
    NiBinaryStream* out = stream.m_pkOstr;
    unsigned int size = 4;
    out->m_uiAbsoluteCurrentPos += out->m_pfnWrite(out, &m_fFloatValue, 4, &size, 1);
}

namespace fnv_00a408f0 {
struct M76Arr
{
    void* vtbl;
    void* data;
    unsigned short m_usMaxSize;
    unsigned short m_usESize;
    unsigned short pad0c;
    unsigned short m_usGrowBy;
    void SetSize(unsigned int);
    void SetAt(unsigned int, char*&);
    void Add(char* item)
    {
        unsigned int index = m_usESize;
        if (index >= m_usMaxSize)
            SetSize(index + m_usGrowBy);
        SetAt(index, item);
    }
};
// Appends the base interpolator strings, type name, and formatted float value.
// @fnv 0x00a408f0
// pdb: NiBlendFloatInterpolator::GetViewerStrings | NiBlendFloatInterpolator.obj | retail, string-set bridge, high
// pdb params: pkStrings
void __fastcall AppendFloatValueStrings(NiBlendFloatInterpolator* self, int, M76Arr* pkStrings)
{
    self->NiBlendInterpolator::AppendInterpolatorStrings(reinterpret_cast<StrArr*>(pkStrings));
    pkStrings->Add(NiViewerStrings_NiGetViewerString_Title(NiBlendFloatInterpolator::ms_RTTI.m_pcName));
    pkStrings->Add(NiGetViewerString_00a7d550("m_fFloatValue", self->m_fFloatValue));
}
}  // namespace fnv_00a408f0

// @fnv 0x00a405f0
NiObject* NiBlendFloatInterpolator::MakeClone(CloningProcess& process)
{
    auto* copy = new NiBlendFloatInterpolator(false, 0.f, 0);
    NiBlendInterpolator::CopyMembers(copy, process);
    copy->m_fFloatValue = m_fFloatValue;
    return copy;
}
