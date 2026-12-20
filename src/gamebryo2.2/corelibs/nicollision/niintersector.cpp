#include "NiIntersector.h"
#include "MemoryManagerGlobals.h"
#include <cfloat>

// @fnv 0x00eae720
NiIntersector::NiIntersector(float maxTime, float step, float tolerance, int iterations)
    : m_fMaxTime(maxTime), m_fStep(step), m_fInvStep(1.0f / step), m_fTolerance(tolerance),
      m_iMaxIter(iterations), m_eResult(Pending), m_fTime(FLT_MAX)
{
    m_kPoint.x = m_kPoint.y = m_kPoint.z = FLT_MAX;
    m_kNormal = m_kPoint;
}

// @fnv 0x00eae6d0
// The compiler supplies the scalar deleting destructor at 00EAE770.
NiIntersector::~NiIntersector() = default;

void NiIntersector::operator delete(void* p) noexcept
{
    g_memoryManager.Deallocate(p);
}

// @fnv 0x00eae6e0
void NiIntersector::Test(const NiPoint3& v0, const NiPoint3& v1)
{
    Find(v0, v1);
}

// @fnv 0x00eae6f0
float NiIntersector::GetContactTime() const { return m_fTime; }

// @fnv 0x00eae700
const NiPoint3& NiIntersector::GetContactPoint() const { return m_kPoint; }

// @fnv 0x00eae710
const NiPoint3& NiIntersector::GetContactNormal() const { return m_kNormal; }

// @fnv 0x00eae7a0
void NiIntersector::Find(const NiPoint3& v0, const NiPoint3& v1)
{
    float x = 0.0f;
    float fValue = Pseudodistance(v0, v1, x);
    if (fValue <= -m_fTolerance)
    {
        m_fTime = x;
        m_eResult = Overlap;
        ComputeContactInformation(v0, v1);
        return;
    }
    if (fValue <= FLT_EPSILON)
    {
        m_fTime = x;
        m_eResult = Contact;
        ComputeContactInformation(v0, v1);
        return;
    }
    if (v0.x == v1.x && v0.y == v1.y && v0.z == v1.z)
    {
        m_fTime = FLT_MAX;
        m_eResult = Separated;
        return;
    }
    float fPrevValue = Pseudodistance(v0, v1, x - m_fStep);
    float slope = (fValue - fPrevValue) * m_fInvStep;
    if (slope >= 0.0f)
    {
        m_fTime = FLT_MAX;
        m_eResult = Separated;
        return;
    }
    float fMaxValue = Pseudodistance(v0, v1, m_fMaxTime);
    if (fMaxValue > 0.0f)
    {
        fPrevValue = Pseudodistance(v0, v1, m_fMaxTime - m_fStep);
        float maxSlope = (fMaxValue - fPrevValue) * m_fInvStep;
        if (maxSlope < 0.0f)
        {
            m_fTime = FLT_MAX;
            m_eResult = Separated;
            return;
        }
    }
    for (int iIter = 1; iIter <= m_iMaxIter; iIter++)
    {
        x = x - fValue / slope;
        if (x > m_fMaxTime)
        {
            m_fTime = FLT_MAX;
            m_eResult = Separated;
            return;
        }
        fValue = Pseudodistance(v0, v1, x);
        if (fValue <= m_fTolerance)
        {
            m_fTime = x;
            m_eResult = Contact;
            ComputeContactInformation(v0, v1);
            return;
        }
        fPrevValue = Pseudodistance(v0, v1, x - m_fStep);
        slope = (fValue - fPrevValue) * m_fInvStep;
        if (slope >= 0.0f)
        {
            m_fTime = FLT_MAX;
            m_eResult = Separated;
            return;
        }
    }
    // The PC accepts the last iteration using the coordinates of the last
    // probe (possibly x-step), without another Pseudodistance evaluation.
    m_fTime = x;
    m_eResult = Contact;
    ComputeContactInformation(v0, v1);
}
