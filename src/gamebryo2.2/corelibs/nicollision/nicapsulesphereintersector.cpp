
// src/gamebryo2.2/corelibs/nicollision/nicapsulesphereintersector.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nicollision/nicapsulesphereintersector.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "NiCapsuleContact.h"
#include "NiCapsuleBV.h"
#include "NiSphereBV.h"
#include <cfloat>

namespace
{
    NiPoint3 SphereCenter(const NiSphere& sphere)
    {
        NiPoint3 center;
        center.x = sphere.m_kCenter;
        center.y = sphere.y;
        center.z = sphere.z;
        return center;
    }
}

// @fnv 0x00eae9e0
NiCapsuleSphereIntersector::NiCapsuleSphereIntersector(const NiCapsuleBV& capsule, const NiSphereBV& sphere,
    float maxTime, float step, float tolerance, int iterations)
    : NiIntersector(maxTime, step, tolerance, iterations), m_pkCapsule(&capsule), m_pkSphere(&sphere),
      m_fParameter(FLT_MAX)
{
    const float sum = capsule.m_kCapsule.m_fRadius + sphere.m_kSphere.m_fRadius;
    m_fInvRadiusSqr = static_cast<float>(1.0 / (double(sum) * sum));
}

// @fnv 0x00eaea50
float NiCapsuleSphereIntersector::Pseudodistance(const NiPoint3& v0, const NiPoint3& v1, float time)
{
    NiSegment axis = m_pkCapsule->m_kCapsule.m_kSegment;
    NiPoint3 center = SphereCenter(m_pkSphere->m_kSphere);
    NiCapsuleContact::Translate(axis.m_kOrigin, v0, time);
    NiCapsuleContact::Translate(center, v1, time);
    const float d2 = DistanceSquaredToSegment(center, axis, m_fParameter);
    return static_cast<float>(double(d2) * m_fInvRadiusSqr - 1.0);
}

// @fnv 0x00eaeb50
void NiCapsuleSphereIntersector::ComputeContactInformation(const NiPoint3& v0, const NiPoint3& v1)
{
    const auto& capsule = m_pkCapsule->m_kCapsule;
    const auto a = capsule.m_kSegment.GetPoint(m_fParameter);
    NiCapsuleContact::Compute(*this, a, SphereCenter(m_pkSphere->m_kSphere), capsule.m_fRadius, v0, v1);
}
