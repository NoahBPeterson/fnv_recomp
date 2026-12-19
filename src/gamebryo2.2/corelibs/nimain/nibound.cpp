
// src/gamebryo2.2/corelibs/nimain/nibound.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nimain/nibound.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "NiDefaultBound.h"
#include "fnv_native_viewer_strings.inl"

// PC 0x006240d0 constructs the center only. The caller supplies the radius.
NiBound::NiBound() = default;

// PC 0x011f4288: zero-initialized until the NiMain startup reset. Scene
// queries use this bound when the object has not allocated a world bound.
NiBound DAT_011f4288;

// Formats and returns a string containing the prefix, center coordinates, and bound radius.
// @fnv 0x00a7fb20
// src: XBOX_PDB 0x00a7fb20
// pdb: NiBound::GetViewerString | NiBound.obj | retail, string-set bridge, high
// pdb params: pPrefix
// pdb locals: pString, uiLen
char* NiBound::GetViewerString_00a7fb20(const char* pPrefix)
{
    return FormatViewerText(pPrefix, 0x41, "%s = (%g, %g, %g) , %g",
                            m_kCenter.x, m_kCenter.y, m_kCenter.z, m_fRadius);
}
