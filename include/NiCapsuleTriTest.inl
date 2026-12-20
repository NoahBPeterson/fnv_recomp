#include "NiCapsuleBV.h"
#include "NiTriangleTest.h"
#include "NiTrigon.h"
#include "NiSegmentQueries.h"

// @fnv 0x00e9f8c0
// PDB: NiCapsuleBV::CapsuleTriTestIntersect
bool __cdecl CapsuleTriangleIntersect(float time, NiBoundingVolume& volume, const NiPoint3& velocity,
                                      const NiPoint3& origin, const NiPoint3& a, const NiPoint3& b,
                                      const NiPoint3& triVelocity)
{
    const auto& capsule = static_cast<const NiCapsuleBV&>(volume);
    const auto difference = [](NiPoint3 x, const NiPoint3& y) {
        x.x -= y.x;
        x.y -= y.y;
        x.z -= y.z;
        return x;
    };
    const auto dot = [](const NiPoint3& x, const NiPoint3& y) {
        return static_cast<float>(double(x.x) * y.x + double(x.y) * y.y + double(x.z) * y.z);
    };
    const NiTrigon triangle{origin, difference(a, origin), difference(b, origin)};
    NiPoint3 delta = difference(velocity, triVelocity);
    NiPoint3 n = triangle.edge0.Cross(triangle.edge1);
    n *= -1.0f;
    const float radius = capsule.m_kCapsule.m_fRadius;
    const float extent = capsule.m_fExtent > radius ? capsule.m_fExtent : radius;
    const float center = dot(capsule.m_kCenter, n);
    const float plane = dot(origin, n);
    const float diff = center - plane;
    const float planeRadiusSquared = static_cast<float>(double(dot(n, n)) * extent * extent);
    if (double(diff) * diff > planeRadiusSquared)
    {
        n.Unitize_004a0c10();
        const float speed = dot(n, delta);
        NiPoint3 support = n;
        if (center > plane)
        {
            if (speed >= 0)
                return false;
            support *= extent;
            support = difference(capsule.m_kCenter, support);
        }
        else
        {
            if (speed <= 0)
                return false;
            support *= extent;
            support += capsule.m_kCenter;
        }
        const double limit = double(dot(origin, n)) + 0.001f;
        if (dot(support, n) > limit)
        {
            NiPoint3 motion = delta;
            motion *= time;
            support += motion;
            if (dot(support, n) > limit)
                return false;
        }
    }

    const NiSegment& axis = capsule.m_kCapsule.m_kSegment;
    float u, v, s, t, distance;
    if (delta.x == 0 && delta.y == 0 && delta.z == 0)
    {
        distance = SegmentTriangleDistance(axis, triangle, s, u, v);
    }
    else
    {
        delta *= time;
        const NiParallelogram swept{axis.m_kOrigin, axis.m_kDirection, delta};
        distance = TriangleParallelogramDistance(triangle, swept, u, v, s, t);
    }
    return distance <= double(radius) * radius;
}
