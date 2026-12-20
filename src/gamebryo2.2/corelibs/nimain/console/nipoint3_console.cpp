// gamebryo2.2/corelibs/nimain/console/nipoint3_console.cpp: free functions (2 functions)

#include "NiPoint3.h"
#include "NiPoint3Sqrt.h"
#include "NiPixelFormat.h"

// @fnv 0x00a62110
// pdb: NiTexture::RendererData::_SDMInit | NiTexture.obj | debug, call graph, medium
// The PC initializer copies all 17 DWORDs of the RGBA descriptor at
// 0x011aa2a0 to the writable renderer default at 0x011f4600.
extern const NiPixelFormat gNiPoint3StartupSrc(NiPixelFormat::ByteLayout::RGBA);
NiPixelFormat gNiPoint3StartupDst = gNiPoint3StartupSrc;

// Normalizes each of count NiPoint3 vectors spaced by stride bytes, scaling by the reciprocal of its length via a lookup table.
// @fnv 0x00a7e960
void NiPoint3::NormalizePoints(NiPoint3* pElementBuffer, unsigned int count, unsigned int stride)
{
    for (unsigned int i = 0; i < count; ++i)
    {
        const float scale = NiPoint3Sqrt::InverseLength(pElementBuffer->x, pElementBuffer->y, pElementBuffer->z);
        pElementBuffer->x *= scale;
        pElementBuffer->y *= scale;
        pElementBuffer->z *= scale;
        pElementBuffer = (NiPoint3*)((char*)pElementBuffer + stride);
    }
}
