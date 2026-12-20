
// src/bssystem/bssearchpath_ob1_variant.cpp - flag-variant unit created 2026-10-24 by flag_proofs.py: contributor code for these functions matched byte for
// byte only under /MT /Od /Oy- /GS /EHsc /Gy /Ob1 (unit src/bssystem/bssearchpath.cpp lists /MT /Od /Oy- /GS /EHsc /Gy). Declarations copied from that unit's skeleton; move the functions
// to their real unit once identified.

// src/bssystem/bssearchpath.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/bssystem/bssearchpath.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.
#include "../../include/BSSearchPath.h"
#include "../../include/MemoryManager.h"

extern MemoryManager g_memoryManager;

void* BSSearchPath::operator new(size_t uiSize) noexcept
{
    return g_memoryManager.Allocate(static_cast<unsigned int>(uiSize));
}

// @fnv 0x00b013f0
// src: COMMUNITY 0x00b013f0
// pdb: BSSearchPath::GetBSSearchPath | BSSearchPath.obj | retail, upstream name already matches, high
NiSearchPath* __cdecl BSSearchPath_GetBSSearchPath()
{
    return new BSSearchPath;
}
