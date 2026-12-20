#include "../../../../include/NiBoolInterpolator.h"
#include "../../../../include/NiBoolData.h"
#include "../../../../include/NiPointer.h"
#include "../../../../include/NiRefObject.h"

// src/gamebryo2.2/corelibs/nianimation/niboolinterpolator_noehsc_variant.cpp - flag-variant unit created 2026-10-27 by flag_proofs.py: contributor code for these functions matched byte for
// byte only under /MT /O2 /GS /Gy (unit src/gamebryo2.2/corelibs/nianimation/niboolinterpolator.cpp lists /MT /O2 /GS /EHsc /Gy).

#include "NiBoolDataPointer.inl"

// @fnv 0x00a53300
// pdb: NiBoolInterpolator::GetSequenceInterpolator | NiBoolInterpolator.obj | retail, object-file gap fill, high
// pdb params: fStartTime, fEndTime
// pdb locals: pkSeqInterp, spNewBoolData
NiInterpolator* NiBoolInterpolator::CloneForTimeRange(float fStartTime, float fEndTime)
{
    NiBoolInterpolator* pkCopy = static_cast<NiBoolInterpolator*>(NiInterpolator::CloneForTimeRange(fStartTime, fEndTime));
    if (m_spBoolData.m_pObject)
    {
        NiPointer<NiBoolData> spData;
        m_spBoolData->GetSequenceData(fStartTime, fEndTime, spData);
        pkCopy->m_spBoolData = spData;
        pkCopy->m_uiLastIdx = 0;
    }
    return pkCopy;
}
