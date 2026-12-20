#pragma once

#include "NiIntersector.h"
#include "NiTrigon.h"

class NiBoundingVolume;
class NiSphereBV;
class NiCapsuleBV;

// Both PC tables end at the same contact routine. The volume pointer is
// borrowed; a shape-specific evaluator reads it, the contact routine never does.
class NiTriIntersector : public NiIntersector
{
public:
    void ComputeContactInformation(const NiPoint3& v0, const NiPoint3& v1) override;

    const NiBoundingVolume* m_pkVolume;
    NiTrigon m_kTri;
    float m_fInvRadiusSqr;
    float m_fParameter0;
    float m_fParameter1;

protected:
    NiTriIntersector(const NiBoundingVolume& volume, float radius, const NiPoint3& origin,
                     const NiPoint3& a, const NiPoint3& b, float time, float step, float tolerance, int iterations);
};

class NiCapsuleTriIntersector : public NiTriIntersector
{
public:
    NiCapsuleTriIntersector(const NiCapsuleBV& capsule, const NiPoint3& origin,
                            const NiPoint3& a, const NiPoint3& b,
                            float time, float step, float tolerance, int iterations);
    float Pseudodistance(const NiPoint3& v0, const NiPoint3& v1, float time) override;
};

class NiSphereTriIntersector : public NiTriIntersector
{
public:
    NiSphereTriIntersector(const NiSphereBV& sphere, const NiPoint3& origin,
                           const NiPoint3& a, const NiPoint3& b,
                           float time, float step, float tolerance, int iterations);
    float Pseudodistance(const NiPoint3& v0, const NiPoint3& v1, float time) override;
};

#if !defined(_WIN64)
static_assert(sizeof(NiSphereTriIntersector) == 0x6c && sizeof(NiCapsuleTriIntersector) == 0x6c &&
              offsetof(NiTriIntersector, m_pkVolume) == 0x38 && offsetof(NiTriIntersector, m_kTri) == 0x3c &&
              offsetof(NiTriIntersector, m_fInvRadiusSqr) == 0x60 &&
              offsetof(NiTriIntersector, m_fParameter0) == 0x64 &&
              offsetof(NiTriIntersector, m_fParameter1) == 0x68, "PC triangle intersector layout");
#endif
