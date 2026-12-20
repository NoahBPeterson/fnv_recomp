// src/gamebryo2.2/corelibs/nicollision/niboxcapsuleintersector.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nicollision/niboxcapsuleintersector.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "NiBoxIntersector.h"
#include "NiBoxQueries.h"
#include "NiBoxBV.h"
#include "NiCapsuleBV.h"
#include <cfloat>

// @fnv 0x00eb3890
NiBoxCapsuleIntersector::NiBoxCapsuleIntersector(const NiBoxBV& box, const NiCapsuleBV& shape,
    float maxTime, float step, float tolerance, int iterations)
    : NiIntersector(maxTime, step, tolerance, iterations), m_pkBox(&box), m_pkCapsule(&shape),
      m_afParameter{FLT_MAX, FLT_MAX, FLT_MAX}
{
    const double radius = shape.m_kCapsule.m_fRadius;
    m_fInvRadiusSqr = static_cast<float>(1.0 / (radius * radius));
}

// @fnv 0x00eb38f0
float NiBoxCapsuleIntersector::Pseudodistance(const NiPoint3& v0, const NiPoint3& v1, float time)
{
    NiBox box = m_pkBox->m_kBox;
    NiPoint3 motion = v0;
    motion *= time;
    box.m_kCenter += motion;
    motion = v1;
    motion *= time;
    NiSegment axis = m_pkCapsule->m_kCapsule.m_kSegment;
    axis.m_kOrigin += motion;
    float t;
    const float d2 = SegmentBoxDistance(axis, box, t,
        m_afParameter[0], m_afParameter[1], m_afParameter[2]);
    return static_cast<float>(double(d2) * m_fInvRadiusSqr - 1.0);
}

// @fnv 0x00eb3a00
void NiBoxCapsuleIntersector::ComputeContactInformation(const NiPoint3& v0, const NiPoint3& v1)
{
    const auto& box = m_pkBox->m_kBox;
    m_kPoint = v0;
    m_kPoint *= m_fTime;
    m_kPoint += box.m_kCenter;
    int side[3];
    for (unsigned i = 0; i < 3; ++i)
    {
        NiPoint3 offset = box.m_akAxis[i];
        offset *= m_afParameter[i];
        m_kPoint += offset;
        // For a zero extent both signs compare equal: the PC tests minus first.
        side[i] = m_afParameter[i] == -box.m_afExtent[i] ? -1 : m_afParameter[i] == box.m_afExtent[i] ? 1 : 0;
    }
    NiPoint3 motion;
    motion.x = v1.x - v0.x;
    motion.y = v1.y - v0.y;
    motion.z = v1.z - v0.z;
    m_kNormal = m_pkBox->GetNormal(side[0], side[1], side[2], motion);
}
