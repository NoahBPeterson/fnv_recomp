// gamebryo2.2/corelibs/nianimation/niblendboolinterpolator.cpp: NiBlendBoolInterpolator (13 functions)

#include "../../../../include/BSFadeNode.h"
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiBlendBoolInterpolator.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiBlendInterpolator.h"
#include "../../../../include/NiInterpolator.h"
// NiStream.h defines BSStreamHeader itself; including BSStreamHeader.h as well causes C2011.
#include "../../../../include/NiStream.h"
#include "NiRefObject_inline.h"
#include "niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"


// @fnv 0x00a56880
// pdb: NiBlendBoolInterpolator::Update | NiBlendBoolInterpolator.obj | retail, upstream name already matches, high
// pdb params: fTime, pkInterpTarget, bValue
// pdb locals: bReturnValue
bool NiBlendBoolInterpolator::UpdateBool(float fTime, NiObjectNET* pkInterpTarget, bool& bValue)
{
    bool updated = false;
    if (m_ucInterpCount == 1)
    {
        updated = StoreSingleValue(fTime, pkInterpTarget, bValue);
    }
    else if (m_ucInterpCount > 0)
    {
        NiBlendInterpolator::NormalizeWeights();
        updated = BlendValues(fTime, pkInterpTarget, bValue);
    }
    m_fLastTime = fTime;
    return updated;
}

// @fnv 0x00a565a0
bool NiBlendBoolInterpolator::InterpolatorIsCorrectType(NiInterpolator* interpolator)
{
    return interpolator->IsBoolValueSupported();
}

// @fnv 0x00a565c0
NiObject* __cdecl NiBlendBoolInterpolator::CreateObject()
{
    return new NiBlendBoolInterpolator(false, 0.f, 0);
}

// @fnv 0x00a568e0
// pdb: NiBlendBoolInterpolator::LoadBinary | NiBlendBoolInterpolator.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiBlendBoolInterpolator::LoadBinary(NiStream& kStream)
{
    NiBlendInterpolator::LoadBinary(kStream);
    NiBinaryStream* __restrict input = kStream.m_pkIstr;
    unsigned int size = 1;
    input->m_uiAbsoluteCurrentPos += input->m_pfnRead(input, &m_bBoolValue, 1, &size, 1);
}

// @fnv 0x00a56560
NiBlendBoolInterpolator::NiBlendBoolInterpolator(bool managerControlled, float weightThreshold, unsigned char arraySize)
    : NiBlendInterpolator(managerControlled, weightThreshold, arraySize), m_bBoolValue(NiInterpolator::INVALID_BOOL)
{
}

// @fnv 0x00a565f0
bool NiBlendBoolInterpolator::IsEqual(NiObject* object) const
{
    return NiBlendInterpolator::IsEqual(object) &&
           m_bBoolValue == static_cast<NiBlendBoolInterpolator*>(object)->m_bBoolValue;
}

// @fnv 0x00fb5480
const NiRTTI NiBlendBoolInterpolator::ms_RTTI("NiBlendBoolInterpolator", &NiBlendInterpolator::ms_RTTI);

// @fnv 0x00a56620
const NiRTTI* NiBlendBoolInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a56650
NiObject* NiBlendBoolInterpolator::MakeClone(CloningProcess& process)
{
    auto* copy = new NiBlendBoolInterpolator(false, 0.f, 0);
    NiBlendInterpolator::CopyMembers(copy, process);
    copy->m_bBoolValue = m_bBoolValue;
    return copy;
}

// @fnv 0x00a566a0
// src: XBOX_RETAIL_PDB 0x00a566a0
// pdb: NiBlendBoolInterpolator::StoreSingleValue | NiBlendBoolInterpolator.obj | retail, object-file run extension, high
// pdb params: fTime, pkInterpTarget, bValue
// pdb locals: bSuccess
bool NiBlendBoolInterpolator::StoreSingleValue(float fTime, NiObjectNET* pkInterpTarget, bool& bValue)
{
    if (m_uFlags & 1)
        fTime = m_fSingleTime;
    if (fTime == NiBlendInterpolator::INVALID_TIME)
        return false;
    if (m_pkSingleInterpolator->UpdateBool(fTime, pkInterpTarget, bValue))
    {
        m_bBoolValue = bValue;
        return true;
    }
    bValue = false;
    m_bBoolValue = NiInterpolator::INVALID_BOOL;
    return false;
}

// @fnv 0x00a56920
// pdb: NiBlendBoolInterpolator::SaveBinary | NiBlendBoolInterpolator.obj | retail, object-file gap fill, high
// pdb params: kStream
void NiBlendBoolInterpolator::SaveBinary(NiStream& stream)
{
    NiBlendInterpolator::SaveBinary(stream);
    NiBinaryStream* out = stream.m_pkOstr;
    unsigned int size = 1;
    out->m_uiAbsoluteCurrentPos += out->m_pfnWrite(out, &m_bBoolValue, 1, &size, 1);
}

namespace fnv_00a56960 {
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
// Calls FUN_00a38080, then appends the result of FUN_00a7d330 and the formatted "m_bBoolValue" string to pkStrings.
// @fnv 0x00a56960
// pdb: NiBlendBoolInterpolator::GetViewerStrings | NiBlendBoolInterpolator.obj | retail, string-set bridge, high
// pdb params: pkStrings
void __fastcall AddBoolValueStrings(NiBlendBoolInterpolator* self, int, M76Arr* pkStrings)
{
    self->NiBlendInterpolator::AppendInterpolatorStrings(reinterpret_cast<StrArr*>(pkStrings));
    pkStrings->Add(NiViewerStrings_NiGetViewerString_Title(NiBlendBoolInterpolator::ms_RTTI.m_pcName));
    pkStrings->Add(NiGetViewerString_00a7d410("m_bBoolValue", self->m_bBoolValue));
}
}  // namespace fnv_00a56960

// Accumulates successful interpolator updates by normalized weight; when any update succeeds, sets both boolean values using a 0.5 threshold.
// @fnv 0x00a56710
// src: XBOX_RETAIL_PDB 0x00a56710
// pdb: NiBlendBoolInterpolator::BlendValues | NiBlendBoolInterpolator.obj | retail, object-file run extension, high
// pdb params: fTime, pkInterpTarget, bValue
// pdb locals: bModifiedValue, fTotalNormalizedWeights, fBlendValue, uc, pkInterpolator, fUpdateTime, bSuccess, fValue
bool NiBlendBoolInterpolator::BlendValues(float fTime, NiObjectNET* pkInterpTarget, bool& bValue)
{
    float fTotalValue = 0.0f;
    float fTotalWeight = 1.0f;
    bool bModifiedValue = false;
    for (unsigned char uc = 0; uc < m_ucArraySize; uc++)
    {
        const auto& item = m_pkInterpArray[uc];
        NiInterpolator* child = item.m_spControllerInterpolator.m_pObject;
        if (!child || !(item.m_fNormalizedWeight > 0.0f))
            continue;

        const float time = (m_uFlags & 1) ? item.m_fLastEvaluationTime : fTime;
        bool value;
        if (time == NiBlendInterpolator::INVALID_TIME || !child->UpdateBool(time, pkInterpTarget, value))
        {
            fTotalWeight -= m_pkInterpArray[uc].m_fNormalizedWeight;
            continue;
        }

        // PC reloads the weight after the child runs and accumulates the output byte.
        const unsigned char raw = *reinterpret_cast<const unsigned char*>(&value);
        fTotalValue += m_pkInterpArray[uc].m_fNormalizedWeight * raw;
        bModifiedValue = true;
    }
    if (!bModifiedValue)
    {
        bValue = false;
        m_bBoolValue = NiInterpolator::INVALID_BOOL;
        return false;
    }
    float fValue = fTotalValue / fTotalWeight;
    if (fValue < 0.5f)
    {
        m_bBoolValue = false;
        bValue = false;
    }
    else
    {
        m_bBoolValue = true;
        bValue = true;
    }
    return true;
}
