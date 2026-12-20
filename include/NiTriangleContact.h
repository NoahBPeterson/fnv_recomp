#pragma once
#include <type_traits>

#include "NiTriIntersector.h"
#include "NiTriangleTest.h"

namespace NiCollision
{
inline NiPoint3 Difference(NiPoint3 p, const NiPoint3& q)
{
    p.x -= q.x;
    p.y -= q.y;
    p.z -= q.z;
    return p;
}

// Shared tail of EAC3F0 and E9FDC0. Each shape supplies its own distance
// query, plane extent and evaluator. Early rejection leaves all outputs alone.
template<class Query, class Shape>
bool FindRoundedContact(const Shape& shape, const NiPoint3& center, float extent, float radiusSquared,
    const NiTrigon& triangle, float separation, float u, float v,
    float time, const NiPoint3& velocity, const NiPoint3& b, const NiPoint3& c,
    const NiPoint3& triVelocity, float& contactTime, NiPoint3& point,
    bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    if (separation <= 0)
    {
        contactTime = 0;
        point = triangle.origin;
        NiPoint3 du = triangle.edge0, dv = triangle.edge1;
        du *= u;
        dv *= v;
        point += du;
        point += dv;
        if (calcNormals)
        {
            normal1 = triangle.GetNormal();
            normal0 = normal1;
            normal0 *= -1;
        }
        return true;
    }

    const NiPoint3 motion = Difference(velocity, triVelocity);
    const float speedSquared = motion.DotProduct(motion);
    if (double(speedSquared) * time <= 1.0e-5f)
        return false;

    NiPoint3 normal = triangle.edge0.Cross(triangle.edge1);
    normal *= -1;
    const float centerPlane = center.DotProduct(normal);
    const float trianglePlane = triangle.origin.DotProduct(normal);
    const float distance = centerPlane - trianglePlane;
    const float n2 = normal.DotProduct(normal);
    // The sphere uses its already rounded squared radius; the capsule
    // multiplies by its pseudo-radius twice before rounding.
    const float bound = std::is_same_v<Query, NiSphereTriIntersector>
        ? n2 * radiusSquared : static_cast<float>(double(n2) * extent * extent);
    if (double(distance) * distance > bound)
    {
        normal.Unitize_004a0c10();
        const float speed = motion.DotProduct(normal);
        NiPoint3 support = normal;
        support *= extent;
        if (centerPlane > trianglePlane)
        {
            if (speed >= 0)
                return false;
            support = Difference(center, support);
        }
        else
        {
            if (speed <= 0)
                return false;
            support += center;
        }
        // The PC plane cutoff is one-sided, even when the winding is reversed.
        const double limit = double(triangle.origin.DotProduct(normal)) + 0.001f;
        if (normal.DotProduct(support) > limit)
        {
            NiPoint3 displacement = motion;
            displacement *= time;
            support += displacement;
            if (normal.DotProduct(support) > limit)
                return false;
        }
    }

    Query query(shape, triangle.origin, b, c, time, 0.001f, 0.0001f, 32);
    query.Find(velocity, triVelocity);
    contactTime = query.GetContactTime();
    if (query.GetIntersectionType() != NiIntersector::Overlap && query.GetIntersectionType() != NiIntersector::Contact)
        return false;
    point = query.GetContactPoint();
    if (calcNormals)
    {
        normal0 = query.GetContactNormal();
        normal1 = normal0;
        normal1 *= -1;
    }
    return true;
}
}
