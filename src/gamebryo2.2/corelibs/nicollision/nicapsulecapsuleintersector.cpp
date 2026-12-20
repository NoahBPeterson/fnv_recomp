
// src/gamebryo2.2/corelibs/nicollision/nicapsulecapsuleintersector.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nicollision/nicapsulecapsuleintersector.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "NiCapsuleContact.h"
#include "NiCapsuleBV.h"
#include <cfloat>

// @fnv 0x00eaedc0
NiCapsuleCapsuleIntersector::NiCapsuleCapsuleIntersector(const NiCapsuleBV& first, const NiCapsuleBV& second,
    float maxTime, float step, float tolerance, int iterations)
    : NiIntersector(maxTime, step, tolerance, iterations), m_pkCapsule0(&first), m_pkCapsule1(&second),
      m_afParameter{FLT_MAX, FLT_MAX}
{
    const float sum = first.m_kCapsule.m_fRadius + second.m_kCapsule.m_fRadius;
    m_fInvRadiusSqr = static_cast<float>(1.0 / (double(sum) * sum));
}

// @fnv 0x00eaee50
float NiCapsuleCapsuleIntersector::Pseudodistance(const NiPoint3& v0, const NiPoint3& v1, float time)
{
    NiSegment a = m_pkCapsule0->m_kCapsule.m_kSegment;
    NiSegment b = m_pkCapsule1->m_kCapsule.m_kSegment;
    NiCapsuleContact::Translate(a.m_kOrigin, v0, time);
    NiCapsuleContact::Translate(b.m_kOrigin, v1, time);
    const float d2 = NiSqrDistance_Compute(a, b, m_afParameter[0], m_afParameter[1]);
    return static_cast<float>(double(d2) * m_fInvRadiusSqr - 1.0);
}

// @fnv 0x00eaef80
void NiCapsuleCapsuleIntersector::ComputeContactInformation(const NiPoint3& v0, const NiPoint3& v1)
{
    const auto& first = m_pkCapsule0->m_kCapsule;
    const auto& second = m_pkCapsule1->m_kCapsule;
    const NiPoint3 a = first.m_kSegment.GetPoint(m_afParameter[0]);
    const NiPoint3 b = second.m_kSegment.GetPoint(m_afParameter[1]);
    NiCapsuleContact::Compute(*this, a, b, first.m_fRadius, v0, v1);
}
