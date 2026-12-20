#include "NiTriangleTest.h"
#include "NiHalfSpaceBV.h"

// @fnv 0x00e9e2c0
bool __cdecl NiHalfSpaceBV_HalfSpaceTriFindIntersect(float time, NiBoundingVolume& volume, const NiPoint3& velocity,
    const NiPoint3& a, const NiPoint3& b, const NiPoint3& c, const NiPoint3& triVelocity,
    float& contactTime, NiPoint3& point, bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    const auto& plane = static_cast<const NiHalfSpaceBV&>(volume).m_kHalfSpacePlane;
    auto project = [&](const NiPoint3& v) {
        return static_cast<float>(double(plane.y) * v.y + double(plane.m_kNormal) * v.x + double(plane.z) * v.z);
    };
    const auto contact = [&](const NiPoint3& vertex, float t, float displacement) {
        contactTime = t;
        point = vertex;
        if (displacement != 0)
        {
            NiPoint3 motion = triVelocity;
            motion *= displacement;
            point += motion;
        }
        if (calcNormals)
        {
            normal1.x = plane.m_kNormal;
            normal1.y = plane.y;
            normal1.z = plane.z;
            normal0 = normal1;
            normal0 *= -1;
        }
        return true;
    };

    const float da = project(a) - plane.m_fConstant;
    if (da >= 0)
        return contact(a, 0, 0);
    const float db = project(b) - plane.m_fConstant;
    if (db >= 0)
        return contact(b, 0, 0);
    const float dc = project(c) - plane.m_fConstant;
    if (dc >= 0)
        return contact(c, 0, 0);

    NiPoint3 relative;
    relative.x = triVelocity.x - velocity.x;
    relative.y = triVelocity.y - velocity.y;
    relative.z = triVelocity.z - velocity.z;
    const float speed = project(relative);
    if (speed <= 0)
        return false;
    const float limit = -time * speed;
    if (!(limit <= da || limit <= db || limit <= dc))
        return false;

    // PC uses the full requested interval for position, not the contact time.
    if (da >= db)
        return da >= dc ? contact(a, -da / speed, time) : contact(c, -dc / speed, time);
    return db >= dc ? contact(b, -db / speed, time) : contact(c, -dc / speed, time);
}
