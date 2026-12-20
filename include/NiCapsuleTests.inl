#include "NiCapsuleBV.h"
#include "NiSegmentQueries.h"
#include "NiSphereBV.h"
#include "NiVolumeQueries.h"

namespace
{
    // Branch on relative velocity before scaling by the query duration.
    bool CapsuleSweep(NiPoint3& delta, float time, const NiPoint3& v0, const NiPoint3& v1)
    {
        delta.x = v1.x - v0.x;
        delta.y = v1.y - v0.y;
        delta.z = v1.z - v0.z;
        if (delta.x == NiPoint3::ZERO.x && delta.y == NiPoint3::ZERO.y && delta.z == NiPoint3::ZERO.z)
            return false;
        delta *= time;
        return true;
    }
}

// @fnv 0x00e9f620
bool __cdecl SweepSphereAgainstCapsule(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1)
{
    const auto& capsule = static_cast<const NiCapsuleBV&>(first).m_kCapsule;
    const auto& sphere = static_cast<const NiSphereBV&>(second).m_kSphere;
    NiSegment sweep;
    sweep.m_kOrigin.x = sphere.m_kCenter;
    sweep.m_kOrigin.y = sphere.y;
    sweep.m_kOrigin.z = sphere.z;
    float s, t;
    const float distance2 = CapsuleSweep(sweep.m_kDirection, time, v0, v1)
        ? NiSqrDistance_Compute(sweep, capsule.m_kSegment, s, t)
        : DistanceSquaredToSegment(sweep.m_kOrigin, capsule.m_kSegment, s);
    const float radius = capsule.m_fRadius + sphere.m_fRadius;
    return distance2 <= radius * radius;
}

// @fnv 0x00e9f760
bool __cdecl IsCapsuleSweptHit(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1)
{
    const auto& a = static_cast<const NiCapsuleBV&>(first).m_kCapsule;
    const auto& b = static_cast<const NiCapsuleBV&>(second).m_kCapsule;
    const auto& axis = b.m_kSegment;
    float r, s, t;
    NiPoint3 delta;
    const float distance2 = CapsuleSweep(delta, time, v0, v1)
        ? SegmentParallelogramDistance(a.m_kSegment, {axis.m_kOrigin, axis.m_kDirection, delta}, r, s, t)
        : NiSqrDistance_Compute(a.m_kSegment, axis, s, t);
    const float radius = a.m_fRadius + b.m_fRadius;
    return distance2 <= radius * radius;
}
