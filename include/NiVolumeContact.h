#pragma once

#include "NiIntersector.h"

namespace NiCollision
{
// The box and capsule wrappers always copy the time even on a miss,
// but leave the point and both normals untouched in that case.
inline bool FindContact(NiIntersector& query, const NiPoint3& v0, const NiPoint3& v1,
    float& time, NiPoint3& point, bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    query.Find(v0, v1);
    time = query.GetContactTime();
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
