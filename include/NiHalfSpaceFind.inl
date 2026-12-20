#include "NiVolumeQueries.h"
#include "NiHalfSpaceBV.h"
#include "NiBoxBV.h"
#include "NiCapsuleBV.h"
#include "NiSphereBV.h"
#include "NiHalfSpaceProjection.h"

namespace
{
    NiPoint3 HalfSpaceNormal(const NiPlane& plane)
    {
        NiPoint3 normal;
        normal.x = plane.m_kNormal;
        normal.y = plane.y;
        normal.z = plane.z;
        return normal;
    }

    // Keep the PC's separate float stores for the scale and translation.
    NiPoint3 HalfSpaceOffset(NiPoint3 point, NiPoint3 direction, float scale)
    {
        direction *= scale;
        point += direction;
        return point;
    }

    void HalfSpaceNormals(const NiPlane& plane, NiPoint3& normal0, NiPoint3& normal1)
    {
        normal1 = HalfSpaceNormal(plane);
        normal0 = normal1;
        normal0 *= -1;
    }

    bool HalfSpaceSweepTime(const NiPlane& plane, float distance, float radius, float time,
                            const NiPoint3& v0, const NiPoint3& v1, float& contactTime)
    {
        const float speed = NiCollision::HalfSpaceSpeed(plane, v0, v1);
        if (speed <= 0 || !(distance + double(time) * speed >= -radius))
            return false;
        contactTime = static_cast<float>(-(double(distance) + radius) / speed);
        return true;
    }
}

// @fnv 0x00e9d2c0
bool __cdecl NiHalfSpaceBV_HalfSpaceSphereFindIntersect(float time, NiBoundingVolume& first,
    const NiPoint3& v0, NiBoundingVolume& second, const NiPoint3& v1,
    float& contactTime, NiPoint3& point, bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    const auto& plane = static_cast<const NiHalfSpaceBV&>(first).m_kHalfSpacePlane;
    const auto& sphere = static_cast<const NiSphereBV&>(second).m_kSphere;
    NiPoint3 center;
    center.x = sphere.m_kCenter;
    center.y = sphere.y;
    center.z = sphere.z;
    const float distance = NiCollision::HalfSpaceProjection(plane, center) - plane.m_fConstant;
    if (distance >= -sphere.m_fRadius)
    {
        contactTime = 0;
        point = HalfSpaceOffset(center, HalfSpaceNormal(plane), -distance);
        if (calcNormals)
            HalfSpaceNormals(plane, normal0, normal1);
        return true;
    }

    if (!HalfSpaceSweepTime(plane, distance, sphere.m_fRadius, time, v0, v1, contactTime))
        return false;
    if (calcNormals)
        HalfSpaceNormals(plane, normal0, normal1);
    // E9D448 -> E9D48F: when normals are disabled, the PC still uses
    // the caller's existing second normal for this final displacement.
    point = HalfSpaceOffset(HalfSpaceOffset(center, v1, contactTime), normal1, sphere.m_fRadius);
    return true;
}

// @fnv 0x00e9d540
bool __cdecl NiHalfSpaceBV_HalfSpaceBoxFindIntersect(float time, NiBoundingVolume& first,
    const NiPoint3& v0, NiBoundingVolume& second, const NiPoint3& v1,
    float& contactTime, NiPoint3& point, bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    const auto& plane = static_cast<const NiHalfSpaceBV&>(first).m_kHalfSpacePlane;
    const auto& box = static_cast<const NiBoxBV&>(second).m_kBox;
    float span[3];
    const float radius = NiCollision::HalfSpaceBoxRadius(plane, box, span);
    const float distance = NiCollision::HalfSpaceProjection(plane, box.m_kCenter) - plane.m_fConstant;
    if (distance >= -radius)
    {
        contactTime = 0;
        point = HalfSpaceOffset(box.m_kCenter, HalfSpaceNormal(plane), -distance);
        if (calcNormals)
            HalfSpaceNormals(plane, normal0, normal1);
        return true;
    }

    if (!HalfSpaceSweepTime(plane, distance, radius, time, v0, v1, contactTime))
        return false;
    point = HalfSpaceOffset(box.m_kCenter, v1, contactTime);
    for (int i = 0; i < 3; ++i)
    {
        if (std::fabs(span[i]) > 0.001f)
            point = HalfSpaceOffset(point, box.m_akAxis[i], span[i] > 0 ? box.m_afExtent[i] : -box.m_afExtent[i]);
    }
    if (calcNormals)
    {
        normal0 = HalfSpaceNormal(plane);
        normal0 *= -1;
        // E9D9F7: this is measured from the original center, not a unit vector.
        normal1.x = point.x - box.m_kCenter.x;
        normal1.y = point.y - box.m_kCenter.y;
        normal1.z = point.z - box.m_kCenter.z;
    }
    return true;
}

// @fnv 0x00e9da30
bool __cdecl NiHalfSpaceBV_HalfSpaceCapsuleFindIntersect(float time, NiBoundingVolume& first,
    const NiPoint3& v0, NiBoundingVolume& second, const NiPoint3& v1,
    float& contactTime, NiPoint3& point, bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    const auto& plane = static_cast<const NiHalfSpaceBV&>(first).m_kHalfSpacePlane;
    const auto& volume = static_cast<const NiCapsuleBV&>(second);
    const auto& capsule = volume.m_kCapsule;
    const auto& origin = capsule.m_kSegment.m_kOrigin;
    const auto& direction = capsule.m_kSegment.m_kDirection;
    const float radius = capsule.m_fRadius;
    // Unlike TestIntersect the PC projects the rounded far endpoint.
    NiPoint3 endpoint = origin;
    endpoint += direction;
    const float d0 = NiCollision::HalfSpaceProjection(plane, origin) - plane.m_fConstant;
    const float d1 = NiCollision::HalfSpaceProjection(plane, endpoint) - plane.m_fConstant;
    if ((d0 < 0 && d1 > 0) || (d0 > 0 && d1 < 0))
    {
        contactTime = 0;
        point = HalfSpaceOffset(origin, direction, static_cast<float>(d0 / (double(d0) - d1)));
    }
    else if (d0 >= -radius || d1 >= -radius)
    {
        // If both caps touch, the original uses the stored center, not
        // a midpoint reconstructed from the segment. Time is already set
        // even if the delegated query fails on inconsistent geometry.
        contactTime = 0;
        const NiPoint3& center = d0 >= -radius ? (d1 >= -radius ? volume.m_kCenter : origin) : endpoint;
        NiSphereBV sphere(1.0f, NiPoint3::ZERO);
        sphere.m_kSphere = {center.x, center.y, center.z, radius};
        return NiHalfSpaceBV_HalfSpaceSphereFindIntersect(time, first, v0, sphere, v1,
            contactTime, point, calcNormals, normal0, normal1);
    }
    else
    {
        const float speed = NiCollision::HalfSpaceSpeed(plane, v0, v1);
        if (speed <= 0)
            return false;
        const float limit = static_cast<float>(-(double(time) * speed + radius));
        if (!(limit <= d0 || limit <= d1))
            return false;

        // E9DD91: near-parallel sweeps use the midpoint for position,
        // but the distance to the far endpoint for contact time.
        constexpr double tolerance = 1.0e-6f;
        const bool originFirst = d1 + tolerance < d0;
        const bool endpointFirst = d0 + tolerance < d1;
        const float distance = originFirst ? d0 : d1;
        contactTime = static_cast<float>(-(double(distance) + radius) / speed);
        const NiPoint3 start = originFirst ? origin :
            (endpointFirst ? endpoint : HalfSpaceOffset(origin, direction, 0.5f));
        point = HalfSpaceOffset(HalfSpaceOffset(start, v1, contactTime), HalfSpaceNormal(plane), radius);
    }
    if (calcNormals)
        HalfSpaceNormals(plane, normal0, normal1);
    return true;
}

// @fnv 0x00e9dfa0
bool __cdecl IntersectPlanes(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1, float& contactTime, NiPoint3& point,
    bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    const auto& a = static_cast<const NiHalfSpaceBV&>(first).m_kHalfSpacePlane;
    const auto& b = static_cast<const NiHalfSpaceBV&>(second).m_kHalfSpacePlane;
    const NiPoint3 n0 = HalfSpaceNormal(a);
    const NiPoint3 n1 = HalfSpaceNormal(b);
    const float dot = NiCollision::HalfSpaceProjection(a, n1);
    if (dot > -0.999999f)
    {
        // This threshold singles out opposing normals only. The PC has
        // no separate branch for exactly coincident normal directions.
        const float inv = static_cast<float>(1.0 / (1.0 - double(dot) * dot));
        const float scale0 = static_cast<float>((a.m_fConstant - double(b.m_fConstant) * dot) * inv);
        const float scale1 = static_cast<float>((b.m_fConstant - double(a.m_fConstant) * dot) * inv);
        contactTime = 0;
        NiPoint3 base = n0;
        base *= scale0;
        point = HalfSpaceOffset(base, n1, scale1);
        if (calcNormals)
        {
            normal0 = n0;
            normal0 *= -1;
            normal1 = n1;
            normal1 *= -1;
        }
        return true;
    }

    if (a.m_fConstant <= -b.m_fConstant)
    {
        contactTime = 0;
        point = n0;
        point *= a.m_fConstant - b.m_fConstant;
    }
    else
    {
        const float speed = NiCollision::HalfSpaceSpeed(a, v0, v1);
        if (speed <= 0 || !(a.m_fConstant <= double(time) * speed - b.m_fConstant))
            return false;
        contactTime = static_cast<float>((double(b.m_fConstant) + a.m_fConstant) / speed);
        NiPoint3 base = n0;
        base *= a.m_fConstant;
        point = HalfSpaceOffset(base, v0, contactTime);
    }
    if (calcNormals)
    {
        normal1 = n0;
        normal0 = n1;
    }
    return true;
}
