#include "NiTriIntersector.h"
#include "NiCapsuleBV.h"
#include <cfloat>

NiTriIntersector::NiTriIntersector(const NiBoundingVolume& volume, float radius, const NiPoint3& origin,
                                   const NiPoint3& a, const NiPoint3& b,
                                   float time, float step, float tolerance, int iterations)
    : NiIntersector(time, step, tolerance, iterations), m_pkVolume(&volume), m_kTri{origin, a, b},
      m_fInvRadiusSqr(static_cast<float>(1.0 / (double(radius) * radius))),
      m_fParameter0(FLT_MAX), m_fParameter1(FLT_MAX)
{
    m_kTri.edge0.x -= origin.x;
    m_kTri.edge0.y -= origin.y;
    m_kTri.edge0.z -= origin.z;
    m_kTri.edge1.x -= origin.x;
    m_kTri.edge1.y -= origin.y;
    m_kTri.edge1.z -= origin.z;
}

// @fnv 0x00eb3750
NiCapsuleTriIntersector::NiCapsuleTriIntersector(const NiCapsuleBV& capsule, const NiPoint3& origin,
                                                 const NiPoint3& a, const NiPoint3& b,
                                                 float time, float step, float tolerance, int iterations)
    : NiTriIntersector(capsule, capsule.m_kCapsule.m_fRadius, origin, a, b, time, step, tolerance, iterations)
{}

// @fnv 0x00eb3640
float NiCapsuleTriIntersector::Pseudodistance(const NiPoint3& v0, const NiPoint3& v1, float time)
{
    NiSegment segment = static_cast<const NiCapsuleBV*>(m_pkVolume)->m_kCapsule.m_kSegment;
    NiTrigon triangle = m_kTri;
    NiPoint3 d0 = v0, d1 = v1;
    segment.m_kOrigin += (d0 *= time);
    triangle.origin += (d1 *= time);
    float r;
    const float distance = SegmentTriangleDistance(segment, triangle, r, m_fParameter0, m_fParameter1);
    return static_cast<float>(double(distance) * m_fInvRadiusSqr - 1.0);
}

// @fnv 0x00eb5ce0
// Shared slot +0x10 in the sphere and capsule triangle tables. Only a
// contact (not an initial overlap) advances the point by triangle motion.
void NiTriIntersector::ComputeContactInformation(const NiPoint3&, const NiPoint3& v1)
{
    NiPoint3 a = m_kTri.edge0, b = m_kTri.edge1;
    m_kPoint = m_kTri.origin;
    m_kPoint += (a *= m_fParameter0);
    m_kPoint += (b *= m_fParameter1);
    m_kNormal = m_kTri.GetNormal();
    m_kNormal *= -1;
    if (m_eResult == Contact)
    {
        NiPoint3 translation = v1;
        m_kPoint += (translation *= m_fTime);
    }
}
