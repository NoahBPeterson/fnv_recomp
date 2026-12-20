#include "NiTriangleTest.h"
#include "NiHalfSpaceBV.h"

// @fnv 0x00e9d150
bool __cdecl NiHalfSpaceBV_HalfSpaceTriTestIntersect(float time, NiBoundingVolume& volume, const NiPoint3& velocity,
    const NiPoint3& a, const NiPoint3& b, const NiPoint3& c, const NiPoint3& triVelocity)
{
    const auto& plane = static_cast<const NiHalfSpaceBV&>(volume).m_kHalfSpacePlane;
    auto project = [&](const NiPoint3& v) {
        return static_cast<float>(double(plane.y) * v.y + double(plane.m_kNormal) * v.x + double(plane.z) * v.z);
    };
    const float d0 = project(a) - plane.m_fConstant;
    if (d0 >= 0)
        return true;
    const float d1 = project(b) - plane.m_fConstant;
    if (d1 >= 0)
        return true;
    const float d2 = project(c) - plane.m_fConstant;
    if (d2 >= 0)
        return true;
    NiPoint3 relative;
    relative.x = triVelocity.x - velocity.x;
    relative.y = triVelocity.y - velocity.y;
    relative.z = triVelocity.z - velocity.z;
    const float speed = project(relative);
    if (speed <= 0)
        return false;
    const float limit = -time * speed;
    return limit <= d0 || limit <= d1 || limit <= d2;
}
