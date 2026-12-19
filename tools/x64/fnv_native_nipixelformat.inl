#include "NiPixelFormat.h"

// 0x00a7cca0: the default is an 8-bit palettized texture descriptor.
NiPixelFormat::NiPixelFormat() throw()
{
    m_uiObjectFlags = 1;
    m_ucBitsPerPixel = 8;
    unk02 = 0;
    m_eFormat = FORMAT_PAL;
    m_eTiling = TILE_NONE;
    m_uiRendererHint = 0xffffffffu;
    m_uiExtraData = 0;
    m_akComponents[0] = {COMP_INDEX, REP_INDEX, 8, true, 0};
    for (unsigned i = 1; i < NUM_COMPS; ++i)
        m_akComponents[i] = {COMP_EMPTY, REP_UNKNOWN, 0, true, 0};
}
