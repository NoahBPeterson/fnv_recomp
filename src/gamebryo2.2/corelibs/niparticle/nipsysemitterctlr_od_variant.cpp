
// src/gamebryo2.2/corelibs/niparticle/nipsysemitterctlr_od_variant.cpp - flag-variant unit created 2026-10-17 by flag_variants.py for src/gamebryo2.2/corelibs/niparticle/nipsysemitterctlr.cpp functions whose prologue its flags cannot
// produce (ebp frame in an /O2 unit). Declarations copied from that unit's skeleton; move the functions to their real unit once identified.

#include "../../../../include/NiPSysEmitterCtlr.h"
#include "../../../../include/NiBlendFloatInterpolator.h"
#include "../../../../include/NiFloatInterpolator.h"

// @fnv 0x00639b60
NiFloatInterpolator* NiPSysEmitterCtlr::GetBirthRateInterpolator()
{
    NiInterpolator* source = m_spInterpolator.m_pObject;
    if (source)
    {
        if (auto* rate = static_cast<NiFloatInterpolator*>(source->DynamicCast(&NiFloatInterpolator::ms_RTTI)))
            return rate;
    }

    source = m_spInterpolator.m_pObject;
    auto* blend = source ? static_cast<NiBlendFloatInterpolator*>(
        source->DynamicCast(&NiBlendFloatInterpolator::ms_RTTI)) : nullptr;
    if (!blend)
        return nullptr;
    const unsigned char index = blend->FindHighestWeightIndex();
    return index == 0xff ? nullptr : static_cast<NiFloatInterpolator*>(blend->GetInterpolator(index));
}
