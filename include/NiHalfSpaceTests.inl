#include "NiVolumeQueries.h"
#include "NiHalfSpaceBV.h"
#include "NiBoxBV.h"
#include "NiCapsuleBV.h"
#include "NiSphereBV.h"
#include "NiHalfSpaceProjection.h"

namespace
{
    bool ReachesHalfSpace(const NiPlane& plane, float distance, float radius, float time,
                          const NiPoint3& v0, const NiPoint3& v1)
    {
        if (distance >= -radius)
            return true;
        const float speed = NiCollision::HalfSpaceSpeed(plane, v0, v1);
        return speed > 0 && distance + double(time) * speed >= -radius;
    }
}

// @fnv 0x00e9cd10
bool __cdecl NiHalfSpaceBV_HalfSpaceSphereTestIntersect(float time, NiBoundingVolume& first,
    const NiPoint3& v0, NiBoundingVolume& second, const NiPoint3& v1)
{
    const auto& plane = static_cast<const NiHalfSpaceBV&>(first).m_kHalfSpacePlane;
    const auto& sphere = static_cast<const NiSphereBV&>(second).m_kSphere;
    const float distance = NiCollision::HalfSpaceProjection(plane, sphere.m_kCenter, sphere.y, sphere.z) - plane.m_fConstant;
    return ReachesHalfSpace(plane, distance, sphere.m_fRadius, time, v0, v1);
}

// @fnv 0x00e9cde0
bool __cdecl IsIntersectingFogPlane(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1)
{
    const auto& plane = static_cast<const NiHalfSpaceBV&>(first).m_kHalfSpacePlane;
    const auto& box = static_cast<const NiBoxBV&>(second).m_kBox;
    float span[3];
    const float radius = NiCollision::HalfSpaceBoxRadius(plane, box, span);
    const float distance = NiCollision::HalfSpaceProjection(plane, box.m_kCenter) - plane.m_fConstant;
    return ReachesHalfSpace(plane, distance, radius, time, v0, v1);
}

// @fnv 0x00e9cf50
bool __cdecl NiHalfSpaceBV_HalfSpaceCapsuleTestIntersect(float time, NiBoundingVolume& first,
    const NiPoint3& v0, NiBoundingVolume& second, const NiPoint3& v1)
{
    const auto& plane = static_cast<const NiHalfSpaceBV&>(first).m_kHalfSpacePlane;
    const auto& capsule = static_cast<const NiCapsuleBV&>(second).m_kCapsule;
    const auto& segment = capsule.m_kSegment;
    const float d0 = NiCollision::HalfSpaceProjection(plane, segment.m_kOrigin) - plane.m_fConstant;
    if (d0 >= -capsule.m_fRadius)
        return true;
    // Project the stored segment direction separately, not the far endpoint.
    const float d1 = d0 + NiCollision::HalfSpaceProjection(plane, segment.m_kDirection);
    if (d1 >= -capsule.m_fRadius)
        return true;
    const float speed = NiCollision::HalfSpaceSpeed(plane, v0, v1);
    if (speed <= 0)
        return false;
    const float limit = static_cast<float>(-(double(time) * speed + capsule.m_fRadius));
    return limit <= d0 || limit <= d1;
}

// @fnv 0x00e9d070
bool __cdecl NiHalfSpaceBV_HalfSpaceHalfSpaceTestIntersect(float time, NiBoundingVolume& first,
    const NiPoint3& v0, NiBoundingVolume& second, const NiPoint3& v1)
{
    const auto& a = static_cast<const NiHalfSpaceBV&>(first).m_kHalfSpacePlane;
    const auto& b = static_cast<const NiHalfSpaceBV&>(second).m_kHalfSpacePlane;
    if (NiCollision::HalfSpaceProjection(a, b.m_kNormal, b.y, b.z) > -0.999999f || a.m_fConstant <= -b.m_fConstant)
        return true;
    const float speed = NiCollision::HalfSpaceSpeed(a, v0, v1);
    return speed > 0 && a.m_fConstant <= double(time) * speed - b.m_fConstant;
}
