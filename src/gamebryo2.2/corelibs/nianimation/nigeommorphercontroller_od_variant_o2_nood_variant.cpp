// PC 00A3B700 emits its own title, counts, then one row per target.
#include "NiRefObject_inline.h"
#include "nigeommorphercontroller.h"
#include "../../../../include/NiControllerTypes.h"
#include "../../../../include/NiFloatInterpolator.h"
#include "../../../../include/NiBlendFloatInterpolator.h"
#include "../../../../include/NiViewerStrings.h"
#include <stdio.h>
#include <string.h>

void* __cdecl _NiMalloc_00aa1070(unsigned int);

// @fnv 0x00a3b700
void NiGeomMorpherController::GetViewerStrings(NiViewerStringsArray* strings)
{
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(NiControllerTypes::GeomMorpher.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("NumTargets", GetNumTargets()));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("NumVertsPerTarget",
        m_spMorphData.m_pObject ? m_spMorphData->m_uiNumVertsPerTarget : 0));

    const unsigned int count = GetNumTargets();
    for (unsigned int i = 0; i < count; ++i)
    {
        auto& target = m_spMorphData->m_aMorphTargets[i];
        auto* track = GetInterpolator(static_cast<unsigned short>(i));
        auto* blend = track ? static_cast<NiBlendFloatInterpolator*>(
            track->DynamicCast(&NiBlendFloatInterpolator::ms_RTTI)) : nullptr;
        auto* scalar = track ? static_cast<NiFloatInterpolator*>(
            track->DynamicCast(&NiFloatInterpolator::ms_RTTI)) : nullptr;
        const char* name = target.GetName().m_kHandle;
        char buffer[256];
        if (blend || scalar)
            sprintf(buffer, "%d %s = %0.2f", i, name, blend ? blend->m_fFloatValue : scalar->m_fFloatValue);
        else
            sprintf(buffer, "%d %s", i, name);
        const unsigned int bytes = static_cast<unsigned int>(strlen(buffer)) + 3;
        auto* copy = static_cast<char*>(_NiMalloc_00aa1070(bytes));
        strcpy_s(copy, bytes, buffer);
        AppendViewerString(*strings, copy);
    }
}
