#include "NiTriIntersector.h"
#include "NiSphereBV.h"

// @fnv 0x00eb5e30
NiSphereTriIntersector::NiSphereTriIntersector(const NiSphereBV& sphere, const NiPoint3& origin,
                                              const NiPoint3& a, const NiPoint3& b,
                                              float time, float step, float tolerance, int iterations)
    : NiTriIntersector(sphere, sphere.m_kSphere.m_fRadius, origin, a, b, time, step, tolerance, iterations)
{}

// @fnv 0x00eb5bf0
float NiSphereTriIntersector::Pseudodistance(const NiPoint3& v0, const NiPoint3& v1, float time)
{
    const NiSphere& sphere = static_cast<const NiSphereBV*>(m_pkVolume)->m_kSphere;
    NiPoint3 center;
    center.x = sphere.m_kCenter;
    center.y = sphere.y;
    center.z = sphere.z;
    NiTrigon triangle = m_kTri;
    NiPoint3 d0 = v0, d1 = v1;
    center += (d0 *= time);
    triangle.origin += (d1 *= time);
    const float distance = GetSquaredDistanceToTriangle(center, triangle, m_fParameter0, m_fParameter1);
    return static_cast<float>(double(distance) * m_fInvRadiusSqr - 1.0);
}
