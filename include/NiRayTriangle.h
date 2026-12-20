#pragma once

#include "NiPoint3.h"

class RayTriangleIntersector
{
  public:
    static bool IntersectRayTriangle(const NiPoint3&, const NiPoint3&, const NiPoint3&, const NiPoint3&,
                                     const NiPoint3&, bool, NiPoint3&, float&, float&, float&);
};
