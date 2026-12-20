
// src/gamebryo2.2/corelibs/nimain/bssegmentedtrishape_od_variant.cpp - flag-variant unit created 2026-10-17 by flag_variants.py for src/gamebryo2.2/corelibs/nimain/bssegmentedtrishape.cpp functions whose prologue its flags cannot
// produce (ebp frame in an /O2 unit). Declarations copied from that unit's skeleton; move the functions to their real unit once identified.

// src/gamebryo2.2/corelibs/nimain/bssegmentedtrishape.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nimain/bssegmentedtrishape.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.
#include "../../../../include/BGSTerrainNode.h"
#include "../../../../include/TES.h"
#include "fnv_setting_globals.h"

extern TES* g_TES;

// @fnv 0x006fede0
bool BGSTerrainNode::BGSTerrainNode_CheckIntersectsLoadedRange()
{
    // PC performs wrapping dword arithmetic followed by signed inclusive comparisons.
    const int x = static_cast<int>(g_TES->iCurrentGridX - (g_011c63cc.GetUInt() >> 1));
    const int y = static_cast<int>(g_TES->iCurrentGridY - (g_011c63cc.GetUInt() >> 1));
    return static_cast<int>(x + g_011c63cc.GetUInt()) >= m_sX && x <= static_cast<int>(m_sX + iLevel) &&
           static_cast<int>(y + g_011c63cc.GetUInt()) >= m_sY && y <= static_cast<int>(m_sY + iLevel);
}
