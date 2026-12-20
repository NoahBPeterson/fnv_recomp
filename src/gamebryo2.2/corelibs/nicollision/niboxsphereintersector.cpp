
// src/gamebryo2.2/corelibs/nicollision/niboxsphereintersector.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nicollision/niboxsphereintersector.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "NiBoxIntersector.h"
#include "NiBoxQueries.h"
#include "NiBoxBV.h"
#include "NiSphereBV.h"
#include <cfloat>

// @fnv 0x00eb3c40
NiBoxSphereIntersector::NiBoxSphereIntersector(const NiBoxBV& box, const NiSphereBV& shape,
    float maxTime, float step, float tolerance, int iterations)
    : NiIntersector(maxTime, step, tolerance, iterations), m_pkBox(&box), m_pkSphere(&shape),
      m_afParameter{FLT_MAX, FLT_MAX, FLT_MAX}
{
    const double radius = shape.m_kSphere.m_fRadius;
    m_fInvRadiusSqr = static_cast<float>(1.0 / (radius * radius));
}

// @fnv 0x00eb3ca0
float NiBoxSphereIntersector::Pseudodistance(const NiPoint3& v0, const NiPoint3& v1, float time)
{
    NiBox box = m_pkBox->m_kBox;
    NiPoint3 motion = v0;
    motion *= time;
    box.m_kCenter += motion;
    motion = v1;
    motion *= time;
    const auto& ball = m_pkSphere->m_kSphere;
    motion.x += ball.m_kCenter;
    motion.y += ball.y;
    motion.z += ball.z;
    const float d2 = PointBoxDistance(motion, box,
        m_afParameter[0], m_afParameter[1], m_afParameter[2]);
    return static_cast<float>(double(d2) * m_fInvRadiusSqr - 1.0);
}

// @fnv 0x00eb3d90
void NiBoxSphereIntersector::ComputeContactInformation(const NiPoint3& v0, const NiPoint3& v1)
{
    const auto& box = m_pkBox->m_kBox;
    const auto& sphere = m_pkSphere->m_kSphere;
    NiPoint3 center;
    center.x = sphere.m_kCenter;
    center.y = sphere.y;
    center.z = sphere.z;

    const auto addOffsets = [&] {
        for (unsigned i = 0; i < 3; ++i)
        {
            NiPoint3 offset = box.m_akAxis[i];
            offset *= m_afParameter[i];
            m_kPoint += offset;
        }
    };
    const auto subtract = [](NiPoint3 p, const NiPoint3& q) {
        p.x -= q.x;
        p.y -= q.y;
        p.z -= q.z;
        return p;
    };

    if (m_eResult == Contact)
    {
        m_kPoint = v0;
        m_kPoint *= m_fTime;
        m_kPoint += box.m_kCenter;
        addOffsets();
        NiPoint3 delta = v1;
        delta *= m_fTime;
        center += delta;
    }
    else
    {
        // The overlap path compares the squared speeds, not the relative speed.
        const float difference = v1.DotProduct(v1) - v0.DotProduct(v0);
        if (difference < -1.0e-5f)
        {
            NiPoint3 direction = v0;
            direction.Unitize_004a0c10();
            direction *= sphere.m_fRadius * 2;
            direction = subtract(subtract(box.m_kCenter, direction), center);
            direction.Unitize_004a0c10();
            m_kNormal = direction;
            m_kNormal *= -1;
            direction *= sphere.m_fRadius;
            m_kPoint = center;
            m_kPoint += direction;
            return;
        }
        if (difference > 1.0e-5f)
        {
            m_kPoint = box.m_kCenter;
            addOffsets();
        }
        else
        {
            m_kPoint = center;
            m_kPoint += box.m_kCenter;
            m_kPoint *= 0.5f;
        }
    }
    m_kNormal = subtract(center, m_kPoint);
    m_kNormal.Unitize_004a0c10();
}
