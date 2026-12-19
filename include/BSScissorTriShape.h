#pragma once

#include "NiTriShape.h"
#include "NiLayoutCheck.h"

// PC 00c5cf30: NiTriShape followed by a signed, four-coordinate scissor rectangle.
class BSScissorTriShape : public NiTriShape
{
public:
    BSScissorTriShape(unsigned short usVertices, NiPoint3* pkVertex, NiPoint3* pkNormal,
                      NiColorA* pkColor, NiPoint2* pkTexture, unsigned short usNumTextureSets,
                      NiGeometryData__DataFlags eNBTMethod, unsigned short usTriangles,
                      unsigned short* pusTriList, int aiLeft, int aiTop, int aiRight, int aiBottom);

    int m_iLeft;
    int m_iTop;
    int m_iRight;
    int m_iBottom;
};

FNV_NI_LAYOUT_CHECK(BSScissorTriShape_left, offsetof(BSScissorTriShape, m_iLeft), 0xc4, 0x120);
FNV_NI_LAYOUT_CHECK(BSScissorTriShape_top, offsetof(BSScissorTriShape, m_iTop), 0xc8, 0x124);
FNV_NI_LAYOUT_CHECK(BSScissorTriShape_right, offsetof(BSScissorTriShape, m_iRight), 0xcc, 0x128);
FNV_NI_LAYOUT_CHECK(BSScissorTriShape_bottom, offsetof(BSScissorTriShape, m_iBottom), 0xd0, 0x12c);
FNV_NI_LAYOUT_CHECK(BSScissorTriShape_size, sizeof(BSScissorTriShape), 0xd4, 0x130);
