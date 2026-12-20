#include "NiSphereBV.h"
#include "NiTriangleContact.h"

// @fnv 0x00eac3f0
bool __cdecl SphereTriangleCollision(float time, NiBoundingVolume& volume, const NiPoint3& velocity,
    const NiPoint3& a, const NiPoint3& b, const NiPoint3& c, const NiPoint3& triVelocity,
    float& contactTime, NiPoint3& point, bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    const auto& sphere = static_cast<const NiSphereBV&>(volume);
    NiPoint3 center;
    center.x = sphere.m_kSphere.m_kCenter;
    center.y = sphere.m_kSphere.y;
    center.z = sphere.m_kSphere.z;
    const float radius = sphere.m_kSphere.m_fRadius;
    const float radiusSquared = radius * radius;
    const NiTrigon triangle{a, NiCollision::Difference(b, a), NiCollision::Difference(c, a)};
    float u, v;
    const float separation = GetSquaredDistanceToTriangle(center, triangle, u, v) - radiusSquared;
    return NiCollision::FindRoundedContact<NiSphereTriIntersector>(sphere, center, radius, radiusSquared,
        triangle, separation, u, v, time, velocity, b, c, triVelocity, contactTime, point,
        calcNormals, normal0, normal1);
}
