#pragma once

#include "NiSegment.h"

// The swept segment spans a parallelogram. Its two vectors are edges,
// not the other two vertices of a triangle.
struct NiParallelogram
{
    NiPoint3 m_kStartPoint;
    NiPoint3 m_kPoint1;
    NiPoint3 m_kPoint2;
};

static_assert(sizeof(NiParallelogram) == 0x24 && offsetof(NiParallelogram, m_kPoint1) == 0xc &&
              offsetof(NiParallelogram, m_kPoint2) == 0x18, "PC NiParallelogram layout");

struct NiTrigon;
float __cdecl PointParallelogramDistance(const NiPoint3& point, const NiParallelogram& area,
                                        float& s, float& t);
float __cdecl SegmentParallelogramDistance(const NiSegment& segment, const NiParallelogram& area,
                                          float& r, float& s, float& t);
float __cdecl TriangleParallelogramDistance(const NiTrigon& triangle, const NiParallelogram& area,
                                           float& u, float& v, float& s, float& t);
