
// src/gamebryo2.2/corelibs/nimain/nifrustum.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nimain/nifrustum.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiFrustum.h"

#include "fnv_native_viewer_strings.inl"

// @fnv 0x00a71b70
void NiFrustum::Init(bool orthographic)
{
    ortho = orthographic;
}

// @fnv 0x00a71b80
void NiFrustum::Init(float l, float r, float t, float b, float n, float f, bool orthographic)
{
    left = l;
    right = r;
    top = t;
    bottom = b;
    nearPlane = n;
    farPlane = f;
    ortho = orthographic;
}

// Allocates a buffer sized from the prefix length and formats the frustum's near, far, left, right, top, bottom and ortho values into it, returning the string.
// @fnv 0x00a71bc0
// src: XBOX_PDB 0x00a71bc0
// pdb: NiFrustum::GetViewerString | NiFrustum.obj | retail, string-set bridge, high
// pdb params: pcPrefix
// pdb locals: pcString, uiLen
char* NiFrustum::GetViewerString_00a71bc0(const char* pcPrefix)
{
    return FormatViewerText(pcPrefix, 0x50, "%s = (N=%g,F=%g,L=%g,R=%g,T=%g,B=%g,O=%u)",
                            nearPlane, farPlane, left, right, top, bottom, static_cast<unsigned>(ortho));
}
