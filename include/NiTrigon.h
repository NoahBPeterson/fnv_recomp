#pragma once

#include "NiSegment.h"
#include <cstddef>

// The two vectors are edges relative to the origin, not absolute vertices.
struct NiTrigon
{
    NiPoint3 origin;
    NiPoint3 edge0;
    NiPoint3 edge1;

    NiPoint3 GetNormal() const;
};

static_assert(sizeof(NiTrigon) == 0x24 && offsetof(NiTrigon, edge0) == 0xc &&
              offsetof(NiTrigon, edge1) == 0x18, "PC NiTrigon layout");

float __cdecl GetSquaredDistanceToTriangle(const NiPoint3& point, const NiTrigon& triangle,
                                          float& u, float& v);
float __cdecl SegmentTriangleDistance(const NiSegment& segment, const NiTrigon& triangle,
                                      float& r, float& u, float& v);
