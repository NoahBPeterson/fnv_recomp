#pragma once

#include "NiBoundingVolume.h"
#include "NiPoint3.h"

// PC 0126FA9C: one triangle test per volume tag. A union records
// its first hit, so the volume cannot be const on this shared path.
namespace NiCollision
{
    using TriangleTest = bool __cdecl(float, NiBoundingVolume&, const NiPoint3&,
                                     const NiPoint3&, const NiPoint3&, const NiPoint3&,
                                     const NiPoint3&);
    extern TriangleTest** triangleTests;

    // PC 0126FAA0. Unlike the boolean-only table, this also returns
    // a contact time, point, and (when requested) a pair of normals.
    using TriangleFind = bool __cdecl(float, NiBoundingVolume&, const NiPoint3&,
                                     const NiPoint3&, const NiPoint3&, const NiPoint3&,
                                     const NiPoint3&, float&, NiPoint3&, bool, NiPoint3&, NiPoint3&);
    extern TriangleFind** triangleFinders;
}

NiCollision::TriangleTest NiBoundingVolume_TestTriIntersect;
NiCollision::TriangleTest SphereTriangleSweepTest;
NiCollision::TriangleTest NiBoxBV_BoxTriTestIntersect;
NiCollision::TriangleTest CapsuleTriangleIntersect;
NiCollision::TriangleTest NiUnionBV_UnionTriTestIntersect;
NiCollision::TriangleTest NiHalfSpaceBV_HalfSpaceTriTestIntersect;

NiCollision::TriangleFind NiBoundingVolume_FindTriIntersect;
NiCollision::TriangleFind SphereTriangleCollision;
NiCollision::TriangleFind NiBoxBV_BoxTriFindIntersect;
NiCollision::TriangleFind NiCapsuleBV_CapsuleTriFindIntersect;
NiCollision::TriangleFind NiUnionBV_UnionTriFindIntersect;
NiCollision::TriangleFind NiHalfSpaceBV_HalfSpaceTriFindIntersect;
