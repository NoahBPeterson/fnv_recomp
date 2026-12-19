// gamebryo2.2/corelibs/nimain/console/nipoint3_console.cpp: free functions (2 functions)

#include "NiPoint3.h"
#include "NiPoint3Sqrt.h"

// Compiler-emitted startup initializer: the 17-DWORD startup table (160-byte
// region, first 68 bytes active here) is copied into the BSS buffer at
// process start. The MSVC /O2 .ctors for the global copy-initialization
// below lowers to a frameless "rep movsd" of 17 DWORDs.
struct NiPoint3StartupTable
{
    int data[17];
};

// @fnv 0x00a62110
// pdb: NiTexture::RendererData::_SDMInit | NiTexture.obj | debug, call graph, medium
NiPoint3StartupTable gNiPoint3StartupSrc = {{8193, 1, 0, -1, 0, 0, 0, 264, 1, 0, 264, 2, 0, 264, 3, 0, 264}};
NiPoint3StartupTable gNiPoint3StartupDst = gNiPoint3StartupSrc;

// Normalizes each of count NiPoint3 vectors spaced by stride bytes, scaling by the reciprocal of its length via a lookup table.
// @fnv 0x00a7e960
void NormalizePoints(NiPoint3* pElementBuffer, unsigned int count, unsigned int stride)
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
