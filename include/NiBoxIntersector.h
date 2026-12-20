#pragma once

#include "NiIntersector.h"

class NiBoxBV;
class NiCapsuleBV;
class NiSphereBV;

class NiBoxCapsuleIntersector : public NiIntersector
{
public:
    NiBoxCapsuleIntersector(const NiBoxBV& box, const NiCapsuleBV& capsule,
        float maxTime, float step, float tolerance, int iterations);
    float Pseudodistance(const NiPoint3& v0, const NiPoint3& v1, float time) override;
    void ComputeContactInformation(const NiPoint3& v0, const NiPoint3& v1) override;

    const NiBoxBV* m_pkBox;
    const NiCapsuleBV* m_pkCapsule;
    float m_fInvRadiusSqr;
    float m_afParameter[3];
};

class NiBoxSphereIntersector : public NiIntersector
{
public:
    NiBoxSphereIntersector(const NiBoxBV& box, const NiSphereBV& sphere,
        float maxTime, float step, float tolerance, int iterations);
    float Pseudodistance(const NiPoint3& v0, const NiPoint3& v1, float time) override;
    void ComputeContactInformation(const NiPoint3& v0, const NiPoint3& v1) override;

    const NiBoxBV* m_pkBox;
    const NiSphereBV* m_pkSphere;
    float m_fInvRadiusSqr;
    float m_afParameter[3];
};

#if !defined(_WIN64)
static_assert(sizeof(NiBoxCapsuleIntersector) == 0x50 &&
              offsetof(NiBoxCapsuleIntersector, m_pkBox) == 0x38 &&
              offsetof(NiBoxCapsuleIntersector, m_pkCapsule) == 0x3c &&
              offsetof(NiBoxCapsuleIntersector, m_fInvRadiusSqr) == 0x40 &&
              offsetof(NiBoxCapsuleIntersector, m_afParameter) == 0x44, "PC box capsule intersector layout");
static_assert(sizeof(NiBoxSphereIntersector) == 0x50 &&
              offsetof(NiBoxSphereIntersector, m_pkBox) == 0x38 &&
              offsetof(NiBoxSphereIntersector, m_pkSphere) == 0x3c &&
              offsetof(NiBoxSphereIntersector, m_fInvRadiusSqr) == 0x40 &&
              offsetof(NiBoxSphereIntersector, m_afParameter) == 0x44, "PC box sphere intersector layout");
#endif
