#include "NiVolumeQueries.h"
#include "NiCapsuleIntersector.h"
#include "NiCapsuleBV.h"
#include "NiSphereBV.h"

#include "NiVolumeContact.h"

// @fnv 0x00e9f400
bool __cdecl NiCapsuleBV_CapsuleSphereFindIntersect(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1, float& contactTime, NiPoint3& point,
    bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    NiCapsuleSphereIntersector query(static_cast<const NiCapsuleBV&>(first), static_cast<const NiSphereBV&>(second),
        time, 0.001f, 0.0001f, 32);
    return NiCollision::FindContact(query, v0, v1, contactTime, point, calcNormals, normal0, normal1);
}

// @fnv 0x00e9f510
bool __cdecl NiCapsuleBV_CapsuleCapsuleFindIntersect(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1, float& contactTime, NiPoint3& point,
    bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    NiCapsuleCapsuleIntersector query(static_cast<const NiCapsuleBV&>(first), static_cast<const NiCapsuleBV&>(second),
        time, 0.001f, 0.0001f, 32);
    return NiCollision::FindContact(query, v0, v1, contactTime, point, calcNormals, normal0, normal1);
}
