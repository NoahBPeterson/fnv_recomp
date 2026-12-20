
// src/gamebryo2.2/corelibs/nianimation/niblendinterpolator_ehsc_noehsc_variant.cpp - flag-variant unit created 2026-10-27 by flag_proofs.py: contributor code for these functions matched byte for
// byte only under /MT /O2 /GS /EHs-c- /Gy (unit src/gamebryo2.2/corelibs/nianimation/niblendinterpolator.cpp lists /MT /O2 /GS /EHsc /Gy). Declarations copied from that unit's skeleton; move the functions
// to their real unit once identified.

#include "niblendinterpolator_types_NiBlendInterpolator.h"
#include "niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"

// @fnv 0x00a370b0
NiBlendInterpolator::NiBlendInterpolator(bool managerControlled, float weightThreshold, unsigned char arraySize)
    : m_uFlags(managerControlled ? 1 : 0), m_ucArraySize(arraySize), m_ucInterpCount(0), m_ucSingleIdx(0xff),
      m_cHighPriority(-128), m_cNextHighPriority(-128), m_pkInterpArray(nullptr), m_pkSingleInterpolator(nullptr),
      m_fWeightThreshold(weightThreshold), m_fSingleTime(INVALID_TIME), m_fHighSumOfWeights(INVALID_TIME),
      m_fNextHighSumOfWeights(INVALID_TIME), m_fHighEaseSpinner(INVALID_TIME)
{
    if (arraySize)
        m_pkInterpArray = new NiBlendInterpolator__InterpArrayItem[arraySize];
}
