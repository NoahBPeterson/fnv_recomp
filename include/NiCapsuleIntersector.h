#pragma once

#include "NiIntersector.h"

class NiCapsuleBV;
class NiSphereBV;

class NiCapsuleSphereIntersector : public NiIntersector
{
public:
    NiCapsuleSphereIntersector(const NiCapsuleBV& capsule, const NiSphereBV& sphere,
        float maxTime, float step, float tolerance, int iterations);
    float Pseudodistance(const NiPoint3& v0, const NiPoint3& v1, float time) override;
    void ComputeContactInformation(const NiPoint3& v0, const NiPoint3& v1) override;

    const NiCapsuleBV* m_pkCapsule;
    const NiSphereBV* m_pkSphere;
    float m_fInvRadiusSqr;
    float m_fParameter;
};

class NiCapsuleCapsuleIntersector : public NiIntersector
{
public:
    NiCapsuleCapsuleIntersector(const NiCapsuleBV& first, const NiCapsuleBV& second,
        float maxTime, float step, float tolerance, int iterations);
    float Pseudodistance(const NiPoint3& v0, const NiPoint3& v1, float time) override;
    void ComputeContactInformation(const NiPoint3& v0, const NiPoint3& v1) override;

    const NiCapsuleBV* m_pkCapsule0;
    const NiCapsuleBV* m_pkCapsule1;
    float m_fInvRadiusSqr;
    float m_afParameter[2];
};

#if !defined(_WIN64)
static_assert(sizeof(NiCapsuleSphereIntersector) == 0x48 &&
              offsetof(NiCapsuleSphereIntersector, m_pkCapsule) == 0x38 &&
              offsetof(NiCapsuleSphereIntersector, m_pkSphere) == 0x3c &&
              offsetof(NiCapsuleSphereIntersector, m_fInvRadiusSqr) == 0x40 &&
              offsetof(NiCapsuleSphereIntersector, m_fParameter) == 0x44, "PC capsule sphere intersector layout");
static_assert(sizeof(NiCapsuleCapsuleIntersector) == 0x4c &&
              offsetof(NiCapsuleCapsuleIntersector, m_pkCapsule0) == 0x38 &&
              offsetof(NiCapsuleCapsuleIntersector, m_pkCapsule1) == 0x3c &&
              offsetof(NiCapsuleCapsuleIntersector, m_fInvRadiusSqr) == 0x40 &&
              offsetof(NiCapsuleCapsuleIntersector, m_afParameter) == 0x44, "PC capsule pair intersector layout");
#endif
