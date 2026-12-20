
// src/gamebryo2.2/corelibs/nimain/nicolor.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nimain/nicolor.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiColor.h"
#include "../../../../include/NiColorA.h"
#include "NiStream.h"
#include "NiBinaryStream.h"
#include <initializer_list>

// Writes the four 4-byte fields at offsets 0, 4, 8 and 12 of this object to the stream stored at context+0x250, accumulating bytesWritten.
// @fnv 0x00a698a0
// pdb: NiColorA::SaveBinary | NiColor.obj | retail, call graph, medium
// pdb params: stream
void NiColorA::SaveBinary(NiStream& kStream)
{
    // The PC refreshes the stream between channels and advances by the
    // callback's actual byte count, even on short transfers.
    for (const float* channel : {&r, &g, &b, &a})
    {
        NiBinaryStream* stream = kStream.m_pkOstr;
        unsigned int size = sizeof(float);
        stream->m_uiAbsoluteCurrentPos += stream->m_pfnWrite(stream, channel, sizeof(float), &size, 1);
    }
}
