#pragma once

#include "NiPoint3.h"
#include <cstddef>

class NiIntersector
{
public:
    enum Result { Pending = 0, Separated = 1, Contact = 2, Overlap = 3 };

    NiIntersector(float maxTime, float step, float tolerance, int iterations);
    virtual ~NiIntersector();
    static void operator delete(void* p) noexcept;

    // PC 010F1A84: the first virtual following the destructor forwards
    // to Find, rather than releasing a reference.
    virtual void Test(const NiPoint3& v0, const NiPoint3& v1);
    virtual void Find(const NiPoint3& v0, const NiPoint3& v1);
    virtual float Pseudodistance(const NiPoint3& v0, const NiPoint3& v1, float time) = 0;
    virtual void ComputeContactInformation(const NiPoint3& v0, const NiPoint3& v1) = 0;

    Result GetIntersectionType() const { return m_eResult; }
    float GetContactTime() const;
    const NiPoint3& GetContactPoint() const;
    const NiPoint3& GetContactNormal() const;

    float m_fMaxTime;
    float m_fStep;
    float m_fInvStep;
    float m_fTolerance;
    int m_iMaxIter;
    Result m_eResult;
    float m_fTime;
    NiPoint3 m_kPoint;
    NiPoint3 m_kNormal;
};

#if !defined(_WIN64)
static_assert(sizeof(NiIntersector) == 0x38 &&
              offsetof(NiIntersector, m_fMaxTime) == 4 && offsetof(NiIntersector, m_iMaxIter) == 0x14 &&
              offsetof(NiIntersector, m_eResult) == 0x18 && offsetof(NiIntersector, m_fTime) == 0x1c &&
              offsetof(NiIntersector, m_kPoint) == 0x20 && offsetof(NiIntersector, m_kNormal) == 0x2c,
              "PC NiIntersector layout");
#endif
