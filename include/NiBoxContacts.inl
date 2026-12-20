#include "NiBoxBV.h"
#include "NiBoxIntersector.h"
#include "NiBoxQueries.h"
#include "NiCapsuleBV.h"
#include "NiSphereBV.h"
#include "NiVolumeQueries.h"
#include "NiVolumeContact.h"

#include <cfloat>
#include <cmath>

namespace
{
NiPoint3 PositionDelta(NiPoint3 p, const NiPoint3& q)
{
    p.x -= q.x;
    p.y -= q.y;
    p.z -= q.z;
    return p;
}

bool BoxContainsCenter(const NiBox& box, const NiPoint3& center)
{
    const NiPoint3 d = PositionDelta(center, box.m_kCenter);
    for (unsigned i = 0; i < 3; ++i)
    {
        if (!(std::fabs(box.m_akAxis[i].DotProduct(d)) <= box.m_afExtent[i]))
            return false;
    }
    return true;
}
}

// @fnv 0x00ea3a60
NiPoint3 NiBoxBV::GetNormal(int xSide, int ySide, int zSide, NiPoint3 velocity) const
{
    const int side[] = {xSide, ySide, zSide};
    const bool stationary = velocity.x == 0 && velocity.y == 0 && velocity.z == 0;
    NiPoint3 normal = NiPoint3::ZERO;
    unsigned count = 0;
    for (unsigned i = 0; i < 3; ++i)
    {
        if (side[i] != 1 && side[i] != -1)
            continue;
        NiPoint3 axis = m_kBox.m_akAxis[i];
        if (!stationary && !(std::fabs(axis.DotProduct(velocity)) > FLT_EPSILON))
            continue;
        axis *= static_cast<float>(side[i]);
        normal += axis;
        ++count;
    }
    if (count != 1)
        normal.Unitize_004a0c10();
    return normal;
}

// @fnv 0x00ea7530
bool __cdecl IntersectsSphereAndBox(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1)
{
    const auto& box = static_cast<const NiBoxBV&>(first).m_kBox;
    const auto& sphere = static_cast<const NiSphereBV&>(second).m_kSphere;
    NiPoint3 center;
    center.x = sphere.m_kCenter;
    center.y = sphere.y;
    center.z = sphere.z;
    if (BoxContainsCenter(box, center))
        return true;

    NiPoint3 delta = PositionDelta(v1, v0);
    float x, y, z, d2;
    if (delta.x != 0 || delta.y != 0 || delta.z != 0)
    {
        float t;
        delta *= time;
        d2 = SegmentBoxDistance(NiSegment{center, delta}, box, t, x, y, z);
    }
    else
    {
        d2 = PointBoxDistance(center, box, x, y, z);
    }
    return d2 <= double(sphere.m_fRadius) * sphere.m_fRadius;
}

// @fnv 0x00ea2030
bool __cdecl NiBoxBV_BoxCapsuleTestIntersect(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1)
{
    const auto& box = static_cast<const NiBoxBV&>(first);
    const auto& capsule = static_cast<const NiCapsuleBV&>(second);
    if (BoxContainsCenter(box.m_kBox, capsule.m_kCenter))
        return true;
    NiBoxCapsuleIntersector query(box, capsule, time, 0.001f, 0.0001f, 32);
    query.Test(v0, v1);
    return query.GetIntersectionType() == NiIntersector::Overlap || query.GetIntersectionType() == NiIntersector::Contact;
}

// @fnv 0x00ea3950
bool __cdecl NiBoxBV_BoxSphereFindIntersect(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1, float& contactTime, NiPoint3& point,
    bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    NiBoxSphereIntersector query(static_cast<const NiBoxBV&>(first), static_cast<const NiSphereBV&>(second),
        time, 0.001f, 0.0001f, 32);
    return NiCollision::FindContact(query, v0, v1, contactTime, point, calcNormals, normal0, normal1);
}

// @fnv 0x00ea3c50
bool __cdecl NiBoxBV_BoxCapsuleFindIntersect(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1, float& contactTime, NiPoint3& point,
    bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    NiBoxCapsuleIntersector query(static_cast<const NiBoxBV&>(first), static_cast<const NiCapsuleBV&>(second),
        time, 0.001f, 0.0001f, 32);
    return NiCollision::FindContact(query, v0, v1, contactTime, point, calcNormals, normal0, normal1);
}
