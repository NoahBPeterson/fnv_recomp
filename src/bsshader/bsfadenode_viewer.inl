// The strict game compiles this in BSFadeNode's shader unit. The scene tests
// also need the virtual slot without linking the rest of the renderer.
#include "BSFadeNode.h"
#include "MemoryManagerGlobals.h"
#include "NiExtraData.h"
#include "NiViewerStrings.h"
#include <cfloat>
#include <cstdio>

// @fnv 0x00b4ed70
// src: XBOX_PDB 0x00b4ed70
// pdb: BSFadeNode::GetViewerStrings | BSFadeNode.obj | retail, string-set bridge, high
// pdb params: pkStrings
// pdb locals: message, ftestFarDist, ftestNearDist, pextraData
void BSFadeNode::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiNode::GetViewerStrings(strings);
    auto add = [strings](char* line) { AppendViewerString(*strings, line); };
    add(NiViewerStrings_NiGetViewerString_Title("BSFadeNode"));

    // Distances use fixed precision instead of the generic float viewer.
    auto distance = [add](const char* label, float value)
    {
        auto* line = static_cast<char*>(g_memoryManager.Allocate(64));
        if (line)
        {
            if (value == FLT_MAX)
                std::snprintf(line, 64, "%s = DISABLED", label);
            else
                std::snprintf(line, 64, "%s = %.2f", label, value);
        }
        add(line);
    };
    distance("fNearDistSqr", fNearDistSqr);
    distance("fFarDistSqr", fFarDistSqr);
    add(NiGetViewerString_00a7d4d0("eMultType", eMultType));
    add(NiGetViewerString_00a7d550("fLastFade", fLastFade));
    add(NiGetViewerString_00a7d550("fCurrentFade", fCurrentFade));
    add(NiGetViewerString_00a7d550("fTimeSinceUpdate", fTimeSinceUpdate));
    add(NiGetViewerString_00a7d4d0("iFrameCounter", iFrameCounter));
    add(NiGetViewerString("bFadedIn", (m_uFlags & (1u << 14)) != 0));
    add(NiGetViewerString("bIgnoreFade", (m_uFlags & (1u << 15)) != 0));
    add(NiGetViewerString("bLODFadingOut", (m_uFlags & (1u << 16)) != 0));
    add(NiGetViewerString("bHasMovingSound", (m_uFlags & (1u << 17)) != 0));
    add(NiGetViewerString("bHighDetail", (m_uFlags & (1u << 24)) != 0));

    // The PC key at 0x01202ddc is the interned BSX name, not "FadeNode Anim".
    if (NiExtraData* extra = FUN_00a5bdd0(NiFixedString("BSX")))
        extra->GetViewerStrings(strings);
}
