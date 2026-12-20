#include "NiCapsuleBV.h"
#include "NiTriangleContact.h"

// @fnv 0x00e9fdc0
bool __cdecl NiCapsuleBV_CapsuleTriFindIntersect(float time, NiBoundingVolume& volume, const NiPoint3& velocity,
    const NiPoint3& a, const NiPoint3& b, const NiPoint3& c, const NiPoint3& triVelocity,
    float& contactTime, NiPoint3& point, bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    const auto& capsule = static_cast<const NiCapsuleBV&>(volume);
    const float radius = capsule.m_kCapsule.m_fRadius;
    const float extent = capsule.m_fExtent > radius ? capsule.m_fExtent : radius;
    const float radiusSquared = radius * radius;
    const NiTrigon triangle{a, NiCollision::Difference(b, a), NiCollision::Difference(c, a)};
    float r, u, v;
    const float separation = SegmentTriangleDistance(capsule.m_kCapsule.m_kSegment, triangle, r, u, v) - radiusSquared;
    return NiCollision::FindRoundedContact<NiCapsuleTriIntersector>(capsule, capsule.m_kCenter, extent, radiusSquared,
        triangle, separation, u, v, time, velocity, b, c, triVelocity, contactTime, point,
        calcNormals, normal0, normal1);
}
