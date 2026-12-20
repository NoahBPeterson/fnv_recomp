#include "NiTriangleTest.h"
#include "NiSphereBV.h"
#include "NiTrigon.h"

// @fnv 0x00eac240
bool SphereTriangleSweepTest(float time, NiBoundingVolume& volume, const NiPoint3& velocity,
                             const NiPoint3& a, const NiPoint3& b, const NiPoint3& c,
                             const NiPoint3& triangleVelocity)
{
    const auto& sphere = static_cast<const NiSphereBV&>(volume).m_kSphere;
    const auto difference = [](NiPoint3 lhs, const NiPoint3& rhs) {
        lhs.x -= rhs.x;
        lhs.y -= rhs.y;
        lhs.z -= rhs.z;
        return lhs;
    };
    const NiTrigon triangle{a, difference(b, a), difference(c, a)};
    NiPoint3 center;
    center.x = sphere.m_kCenter;
    center.y = sphere.y;
    center.z = sphere.z;
    NiPoint3 delta = difference(velocity, triangleVelocity);
    float distance, u, v;
    // The PC selects the moving path before scaling by the interval.
    if (delta.x != 0 || delta.y != 0 || delta.z != 0)
    {
        delta *= time;
        float r;
        distance = SegmentTriangleDistance(NiSegment{center, delta}, triangle, r, u, v);
    }
    else
    {
        distance = GetSquaredDistanceToTriangle(center, triangle, u, v);
    }
    return distance <= double(sphere.m_fRadius) * sphere.m_fRadius;
}
