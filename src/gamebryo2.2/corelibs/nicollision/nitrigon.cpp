#include "NiTrigon.h"
#include <cmath>

namespace
{
    NiPoint3 sumOf(NiPoint3 a, const NiPoint3& b)
    {
        a += b;
        return a;
    }

    NiPoint3 differenceOf(NiPoint3 a, const NiPoint3& b)
    {
        a.x -= b.x;
        a.y -= b.y;
        a.z -= b.z;
        return a;
    }

    float dot(const NiPoint3& x, const NiPoint3& y)
    {
        return static_cast<float>(double(x.y) * y.y + double(x.x) * y.x + double(x.z) * y.z);
    }
}

// @fnv 0x00eb3830
NiPoint3 NiTrigon::GetNormal() const
{
    NiPoint3 normal;
    normal.x = static_cast<float>(double(edge0.y) * edge1.z - double(edge0.z) * edge1.y);
    normal.y = static_cast<float>(double(edge0.z) * edge1.x - double(edge0.x) * edge1.z);
    normal.z = static_cast<float>(double(edge0.x) * edge1.y - double(edge0.y) * edge1.x);
    normal.Unitize_004a0c10();
    return normal;
}

// @fnv 0x00eb5450
// Closest point = origin + s*edge0 + t*edge1, with s+t <= 1.
float __cdecl GetSquaredDistanceToTriangle(const NiPoint3& first, const NiTrigon& second, float& s, float& t)
{
    float tmp0;
    float tmp1;
    float numer;
    float denom;
    float fProjS;
    float fProjT;
    const NiPoint3 difference = differenceOf(second.origin, first);
    float a = dot(second.edge0, second.edge0);
    float b = dot(second.edge0, second.edge1);
    float c = dot(second.edge1, second.edge1);
    float d = dot(difference, second.edge0);
    float e = dot(difference, second.edge1);
    float fSqDist = dot(difference, difference);
    float det = fabsf(static_cast<float>(double(a) * c - double(b) * b));
    s = static_cast<float>(double(e) * b - double(d) * c);
    t = static_cast<float>(double(b) * d - double(a) * e);
    if (t + s <= det)
    {
        if (s < 0.0f)
        {
            if (t < 0.0f)
            {
                if (d < 0.0f)
                {
                    t = 0.0f;
                    if (-d >= a)
                    {
                        s = 1.0f;
                        return fabsf(a + 2.0f * d + fSqDist);
                    }
                    fProjS = -d / a;
                    s = fProjS;
                    return fabsf(fProjS * d + fSqDist);
                }
                s = 0.0f;
                if (e >= 0.0f)
                {
                    t = 0.0f;
                    return fabsf(fSqDist);
                }
                if (-e >= c)
                {
                    t = 1.0f;
                    return fabsf(c + 2.0f * e + fSqDist);
                }
                fProjT = -e / c;
                t = fProjT;
                return fabsf(fProjT * e + fSqDist);
            }
            s = 0.0f;
            if (e >= 0.0f)
            {
                t = 0.0f;
                return fabsf(fSqDist);
            }
            if (-e >= c)
            {
                t = 1.0f;
                return fabsf(c + 2.0f * e + fSqDist);
            }
            fProjT = -e / c;
            t = fProjT;
            return fabsf(fProjT * e + fSqDist);
        }
        if (t < 0.0f)
        {
            t = 0.0f;
            if (d >= 0.0f)
            {
                s = 0.0f;
                return fabsf(fSqDist);
            }
            if (-d >= a)
            {
                s = 1.0f;
                return fabsf(a + 2.0f * d + fSqDist);
            }
            fProjS = -d / a;
            s = fProjS;
            return fabsf(fProjS * d + fSqDist);
        }
        det = 1.0f / det;
        s *= det;
        t *= det;
        return fabsf(s * (s * a + t * b + 2.0 * d) + t * (s * b + t * c + 2.0 * e) + fSqDist);
    }
    if (s < 0.0f)
    {
        tmp0 = d + b;
        tmp1 = e + c;
        if (tmp1 > tmp0)
        {
            numer = tmp1 - tmp0;
            denom = a - 2.0 * b + c;
            if (numer >= denom)
            {
                s = 1.0f;
                t = 0.0f;
                return fabsf(a + 2.0f * d + fSqDist);
            }
            fProjS = numer / denom;
            s = fProjS;
            t = 1.0f - fProjS;
            return fabsf((c + 2.0 * e + fSqDist) - numer * s);
        }
        s = 0.0f;
        if (tmp1 <= 0.0f)
        {
            t = 1.0f;
            return fabsf(c + 2.0f * e + fSqDist);
        }
        if (e >= 0.0f)
        {
            t = 0.0f;
            return fabsf(fSqDist);
        }
        fProjT = -e / c;
        t = fProjT;
        return fabsf(fProjT * e + fSqDist);
    }
    if (t < 0.0f)
    {
        tmp0 = e + b;
        tmp1 = d + a;
        if (tmp1 > tmp0)
        {
            numer = tmp1 - tmp0;
            denom = a - 2.0 * b + c;
            if (numer >= denom)
            {
                t = 1.0f;
                s = 0.0f;
                return fabsf(c + 2.0f * e + fSqDist);
            }
            fProjT = numer / denom;
            t = fProjT;
            s = 1.0f - fProjT;
            return fabsf((a + 2.0 * d + fSqDist) - numer * t);
        }
        t = 0.0f;
        if (tmp1 <= 0.0f)
        {
            s = 1.0f;
            return fabsf(a + 2.0f * d + fSqDist);
        }
        if (d >= 0.0f)
        {
            s = 0.0f;
            return fabsf(fSqDist);
        }
        fProjS = -d / a;
        s = fProjS;
        return fabsf(fProjS * d + fSqDist);
    }
    numer = (e + c) - (d + b);
    if (numer <= 0.0f)
    {
        s = 0.0f;
        t = 1.0f;
        return fabsf(c + 2.0f * e + fSqDist);
    }
    denom = a - 2.0 * b + c;
    if (numer >= denom)
    {
        s = 1.0f;
        t = 0.0f;
        return fabsf(a + 2.0f * d + fSqDist);
    }
    fProjS = numer / denom;
    s = fProjS;
    t = 1.0f - fProjS;
    return fabsf((c + 2.0 * e + fSqDist) - numer * s);
}

// @fnv 0x00eb1d20
// Segment parameter r, triangle coordinates s,t. Keep the PC edge test order for ties.
float __cdecl SegmentTriangleDistance(const NiSegment& kSeg, const NiTrigon& kTri, float& fR, float& fS, float& fT)
{
    NiPoint3 kDiff = differenceOf(kTri.origin, kSeg.m_kOrigin);
    float fA00 = dot(kSeg.m_kDirection, kSeg.m_kDirection);
    float fA01 = -dot(kSeg.m_kDirection, kTri.edge0);
    float fA02 = -dot(kSeg.m_kDirection, kTri.edge1);
    float fA11 = dot(kTri.edge0, kTri.edge0);
    float fA12 = dot(kTri.edge0, kTri.edge1);
    float fA22 = dot(kTri.edge1, kTri.edge1);
    float fB0 = -dot(kDiff, kSeg.m_kDirection);
    float fB1 = dot(kDiff, kTri.edge0);
    float fB2 = dot(kDiff, kTri.edge1);

    NiSegment kTriSeg;
    NiPoint3 kPt;
    float fSqrDist, fSqrDist0, fR0, fS0, fT0;

    // 00eb1dfa keeps the raw cross; its length participates in fTol below.
    NiPoint3 kN(kTri.edge0.Cross(kTri.edge1));
    double dY = kSeg.m_kDirection.y;
    double dX = kSeg.m_kDirection.x;
    double dZ = kSeg.m_kDirection.z;
    float fDot = fabsf(dot(kN, kSeg.m_kDirection));
    float fNLen = sqrtf(dot(kN, kN));
    float fDLen = sqrtf((float)(dX * dX + dY * dY + dZ * dZ));
    float fTol = (float)(fDLen * fNLen * static_cast<double>(1.0e-5f));

    if (fDot > fTol)
    {

        float fCof00 = fA11 * fA22 - fA12 * fA12;
        float fCof01 = fA02 * fA12 - fA01 * fA22;
        float fCof02 = fA01 * fA12 - fA02 * fA11;
        float fCof11 = fA00 * fA22 - fA02 * fA02;
        float fCof12 = fA02 * fA01 - fA00 * fA12;
        float fCof22 = fA00 * fA11 - fA01 * fA01;
        float fDet = fA00 * fCof00 + fA01 * fCof01 + fA02 * fCof02;
        float fInvDet = 1.0f / fDet;
        float fRhs0 = -fB0 * fInvDet;
        float fRhs1 = -fB1 * fInvDet;
        float fRhs2 = -fB2 * fInvDet;

        fR = fCof00 * fRhs0 + fCof01 * fRhs1 + fCof02 * fRhs2;
        fS = fCof01 * fRhs0 + fCof11 * fRhs1 + fCof12 * fRhs2;
        fT = fCof02 * fRhs0 + fCof12 * fRhs1 + fCof22 * fRhs2;

        if (fR < 0.0f)
        {
            if (fS + fT <= 1.0)
            {
                if (fS < 0.0f)
                {
                    if (fT < 0.0f)  // region 4m
                    {
                        kTriSeg.m_kOrigin = kTri.origin;
                        kTriSeg.m_kDirection = kTri.edge1;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fT);
                        fS = 0.0f;
                        kTriSeg.m_kOrigin = kTri.origin;
                        kTriSeg.m_kDirection = kTri.edge0;
                        fSqrDist0 = NiSqrDistance_Compute(kSeg, kTriSeg, fR0, fS0);
                        fT0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                        fSqrDist0 = GetSquaredDistanceToTriangle(kSeg.m_kOrigin, kTri, fS0, fT0);
                        fR0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                    else  // region 3m
                    {
                        kTriSeg.m_kOrigin = kTri.origin;
                        kTriSeg.m_kDirection = kTri.edge1;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fT);
                        fS = 0.0f;
                        fSqrDist0 = GetSquaredDistanceToTriangle(kSeg.m_kOrigin, kTri, fS0, fT0);
                        fR0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                }
                else if (fT < 0.0f)  // region 5m
                {
                    kTriSeg.m_kOrigin = kTri.origin;
                    kTriSeg.m_kDirection = kTri.edge0;
                    fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fS);
                    fT = 0.0f;
                    fSqrDist0 = GetSquaredDistanceToTriangle(kSeg.m_kOrigin, kTri, fS0, fT0);
                    fR0 = 0.0f;
                    if (fSqrDist0 < fSqrDist)
                    {
                        fSqrDist = fSqrDist0;
                        fR = fR0;
                        fS = fS0;
                        fT = fT0;
                    }
                }
                else  // region 0m
                {
                    fSqrDist = GetSquaredDistanceToTriangle(kSeg.m_kOrigin, kTri, fS, fT);
                    fR = 0.0f;
                }
            }
            else
            {
                if (fS < 0.0f)  // region 2m
                {
                    kTriSeg.m_kOrigin = kTri.origin;
                    kTriSeg.m_kDirection = kTri.edge1;
                    fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fT);
                    fS = 0.0f;
                    kTriSeg.m_kOrigin = sumOf(kTri.origin, kTri.edge0);
                    kTriSeg.m_kDirection = differenceOf(kTri.edge1, kTri.edge0);
                    fSqrDist0 = NiSqrDistance_Compute(kSeg, kTriSeg, fR0, fT0);
                    fS0 = 1.0f - fT0;
                    if (fSqrDist0 < fSqrDist)
                    {
                        fSqrDist = fSqrDist0;
                        fR = fR0;
                        fS = fS0;
                        fT = fT0;
                    }
                    fSqrDist0 = GetSquaredDistanceToTriangle(kSeg.m_kOrigin, kTri, fS0, fT0);
                    fR0 = 0.0f;
                    if (fSqrDist0 < fSqrDist)
                    {
                        fSqrDist = fSqrDist0;
                        fR = fR0;
                        fS = fS0;
                        fT = fT0;
                    }
                }
                else if (fT < 0.0f)  // region 6m
                {
                    kTriSeg.m_kOrigin = kTri.origin;
                    kTriSeg.m_kDirection = kTri.edge0;
                    fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fS);
                    fT = 0.0f;
                    kTriSeg.m_kOrigin = sumOf(kTri.origin, kTri.edge0);
                    kTriSeg.m_kDirection = differenceOf(kTri.edge1, kTri.edge0);
                    fSqrDist0 = NiSqrDistance_Compute(kSeg, kTriSeg, fR0, fT0);
                    fS0 = 1.0f - fT0;
                    if (fSqrDist0 < fSqrDist)
                    {
                        fSqrDist = fSqrDist0;
                        fR = fR0;
                        fS = fS0;
                        fT = fT0;
                    }
                    fSqrDist0 = GetSquaredDistanceToTriangle(kSeg.m_kOrigin, kTri, fS0, fT0);
                    fR0 = 0.0f;
                    if (fSqrDist0 < fSqrDist)
                    {
                        fSqrDist = fSqrDist0;
                        fR = fR0;
                        fS = fS0;
                        fT = fT0;
                    }
                }
                else  // region 1m
                {
                    kTriSeg.m_kOrigin = sumOf(kTri.origin, kTri.edge0);
                    kTriSeg.m_kDirection = differenceOf(kTri.edge1, kTri.edge0);
                    fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fT);
                    fS = 1.0f - fT;
                    fSqrDist0 = GetSquaredDistanceToTriangle(kSeg.m_kOrigin, kTri, fS0, fT0);
                    fR0 = 0.0f;
                    if (fSqrDist0 < fSqrDist)
                    {
                        fSqrDist = fSqrDist0;
                        fR = fR0;
                        fS = fS0;
                        fT = fT0;
                    }
                }
            }
        }
        else if (fR <= 1.0f)
        {
            if (fS + fT <= 1.0)
            {
                if (fS < 0.0f)
                {
                    if (fT < 0.0f)  // region 4
                    {
                        kTriSeg.m_kOrigin = kTri.origin;
                        kTriSeg.m_kDirection = kTri.edge1;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fT);
                        fS = 0.0f;
                        kTriSeg.m_kOrigin = kTri.origin;
                        kTriSeg.m_kDirection = kTri.edge0;
                        fSqrDist0 = NiSqrDistance_Compute(kSeg, kTriSeg, fR0, fS0);
                        fT0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                    else  // region 3
                    {
                        kTriSeg.m_kOrigin = kTri.origin;
                        kTriSeg.m_kDirection = kTri.edge1;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fT);
                        fS = 0.0f;
                    }
                }
                else if (fT < 0.0f)  // region 5
                {
                    kTriSeg.m_kOrigin = kTri.origin;
                    kTriSeg.m_kDirection = kTri.edge0;
                    fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fS);
                    fT = 0.0f;
                }
                else  // region 0
                {
                    fSqrDist = 0.0f;
                }
            }
            else
            {
                if (fS < 0.0f)  // region 2
                {
                    kTriSeg.m_kOrigin = kTri.origin;
                    kTriSeg.m_kDirection = kTri.edge1;
                    fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fT);
                    fS = 0.0f;
                    kTriSeg.m_kOrigin = sumOf(kTri.origin, kTri.edge0);
                    kTriSeg.m_kDirection = differenceOf(kTri.edge1, kTri.edge0);
                    fSqrDist0 = NiSqrDistance_Compute(kSeg, kTriSeg, fR0, fT0);
                    fS0 = 1.0f - fT0;
                    if (fSqrDist0 < fSqrDist)
                    {
                        fSqrDist = fSqrDist0;
                        fR = fR0;
                        fS = fS0;
                        fT = fT0;
                    }
                }
                else if (fT < 0.0f)  // region 6
                {
                    kTriSeg.m_kOrigin = kTri.origin;
                    kTriSeg.m_kDirection = kTri.edge0;
                    fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fS);
                    fT = 0.0f;
                    kTriSeg.m_kOrigin = sumOf(kTri.origin, kTri.edge0);
                    kTriSeg.m_kDirection = differenceOf(kTri.edge1, kTri.edge0);
                    fSqrDist0 = NiSqrDistance_Compute(kSeg, kTriSeg, fR0, fT0);
                    fS0 = 1.0f - fT0;
                    if (fSqrDist0 < fSqrDist)
                    {
                        fSqrDist = fSqrDist0;
                        fR = fR0;
                        fS = fS0;
                        fT = fT0;
                    }
                }
                else  // region 1
                {
                    kTriSeg.m_kOrigin = sumOf(kTri.origin, kTri.edge0);
                    kTriSeg.m_kDirection = differenceOf(kTri.edge1, kTri.edge0);
                    fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fT);
                    fS = 1.0f - fT;
                }
            }
        }
        else
        {
            if (fS + fT <= 1.0)
            {
                if (fS < 0.0f)
                {
                    if (fT < 0.0f)  // region 4p
                    {
                        kTriSeg.m_kOrigin = kTri.origin;
                        kTriSeg.m_kDirection = kTri.edge1;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fT);
                        fS = 0.0f;
                        kTriSeg.m_kOrigin = kTri.origin;
                        kTriSeg.m_kDirection = kTri.edge0;
                        fSqrDist0 = NiSqrDistance_Compute(kSeg, kTriSeg, fR0, fS0);
                        fT0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                        kPt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                        fSqrDist0 = GetSquaredDistanceToTriangle(kPt, kTri, fS0, fT0);
                        fR0 = 1.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                    else  // region 3p
                    {
                        kTriSeg.m_kOrigin = kTri.origin;
                        kTriSeg.m_kDirection = kTri.edge1;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fT);
                        fS = 0.0f;
                        kPt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                        fSqrDist0 = GetSquaredDistanceToTriangle(kPt, kTri, fS0, fT0);
                        fR0 = 1.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                }
                else if (fT < 0.0f)  // region 5p
                {
                    kTriSeg.m_kOrigin = kTri.origin;
                    kTriSeg.m_kDirection = kTri.edge0;
                    fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fS);
                    fT = 0.0f;
                    kPt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                    fSqrDist0 = GetSquaredDistanceToTriangle(kPt, kTri, fS0, fT0);
                    fR0 = 1.0f;
                    if (fSqrDist0 < fSqrDist)
                    {
                        fSqrDist = fSqrDist0;
                        fR = fR0;
                        fS = fS0;
                        fT = fT0;
                    }
                }
                else  // region 0p
                {
                    kPt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                    fSqrDist = GetSquaredDistanceToTriangle(kPt, kTri, fS, fT);
                    fR = 1.0f;
                }
            }
            else
            {
                if (fS < 0.0f)  // region 2p
                {
                    kTriSeg.m_kOrigin = kTri.origin;
                    kTriSeg.m_kDirection = kTri.edge1;
                    fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fT);
                    fS = 0.0f;
                    kTriSeg.m_kOrigin = sumOf(kTri.origin, kTri.edge0);
                    kTriSeg.m_kDirection = differenceOf(kTri.edge1, kTri.edge0);
                    fSqrDist0 = NiSqrDistance_Compute(kSeg, kTriSeg, fR0, fT0);
                    fS0 = 1.0f - fT0;
                    if (fSqrDist0 < fSqrDist)
                    {
                        fSqrDist = fSqrDist0;
                        fR = fR0;
                        fS = fS0;
                        fT = fT0;
                    }
                    kPt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                    fSqrDist0 = GetSquaredDistanceToTriangle(kPt, kTri, fS0, fT0);
                    fR0 = 1.0f;
                    if (fSqrDist0 < fSqrDist)
                    {
                        fSqrDist = fSqrDist0;
                        fR = fR0;
                        fS = fS0;
                        fT = fT0;
                    }
                }
                else if (fT < 0.0f)  // region 6p
                {
                    kTriSeg.m_kOrigin = kTri.origin;
                    kTriSeg.m_kDirection = kTri.edge0;
                    fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fS);
                    fT = 0.0f;
                    kTriSeg.m_kOrigin = sumOf(kTri.origin, kTri.edge0);
                    kTriSeg.m_kDirection = differenceOf(kTri.edge1, kTri.edge0);
                    fSqrDist0 = NiSqrDistance_Compute(kSeg, kTriSeg, fR0, fT0);
                    fS0 = 1.0f - fT0;
                    if (fSqrDist0 < fSqrDist)
                    {
                        fSqrDist = fSqrDist0;
                        fR = fR0;
                        fS = fS0;
                        fT = fT0;
                    }
                    kPt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                    fSqrDist0 = GetSquaredDistanceToTriangle(kPt, kTri, fS0, fT0);
                    fR0 = 1.0f;
                    if (fSqrDist0 < fSqrDist)
                    {
                        fSqrDist = fSqrDist0;
                        fR = fR0;
                        fS = fS0;
                        fT = fT0;
                    }
                }
                else  // region 1p
                {
                    kTriSeg.m_kOrigin = sumOf(kTri.origin, kTri.edge0);
                    kTriSeg.m_kDirection = differenceOf(kTri.edge1, kTri.edge0);
                    fSqrDist = NiSqrDistance_Compute(kSeg, kTriSeg, fR, fT);
                    fS = 1.0f - fT;
                    kPt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                    fSqrDist0 = GetSquaredDistanceToTriangle(kPt, kTri, fS0, fT0);
                    fR0 = 1.0f;
                    if (fSqrDist0 < fSqrDist)
                    {
                        fSqrDist = fSqrDist0;
                        fR = fR0;
                        fS = fS0;
                        fT = fT0;
                    }
                }
            }
        }
        return fSqrDist;
    }
    else
    {
        // segment and triangle are parallel
        NiPoint3& edgeOrigin = kTriSeg.m_kOrigin;
        NiSegment& triangleEdge = kTriSeg;
        edgeOrigin = kTri.origin;
        triangleEdge.m_kDirection = kTri.edge0;
        fSqrDist = NiSqrDistance_Compute(kSeg, triangleEdge, fR, fS);
        fT = 0.0f;

        triangleEdge.m_kDirection = kTri.edge1;
        fSqrDist0 = NiSqrDistance_Compute(kSeg, triangleEdge, fR0, fT0);
        fS0 = 0.0f;
        if (fSqrDist0 < fSqrDist)
        {
            fSqrDist = fSqrDist0;
            fR = fR0;
            fS = fS0;
            fT = fT0;
        }

        edgeOrigin = sumOf(kTri.edge0, edgeOrigin);
        triangleEdge.m_kDirection = differenceOf(triangleEdge.m_kDirection, kTri.edge0);
        fSqrDist0 = NiSqrDistance_Compute(kSeg, triangleEdge, fR0, fT0);
        fS0 = 1.0f - fT0;
        if (fSqrDist0 < fSqrDist)
        {
            fSqrDist = fSqrDist0;
            fR = fR0;
            fS = fS0;
            fT = fT0;
        }

        fSqrDist0 = GetSquaredDistanceToTriangle(kSeg.m_kOrigin, kTri, fS0, fT0);
        fR0 = 0.0f;
        if (fSqrDist0 < fSqrDist)
        {
            fSqrDist = fSqrDist0;
            fR = fR0;
            fS = fS0;
            fT = fT0;
        }

        kPt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
        fSqrDist0 = GetSquaredDistanceToTriangle(kPt, kTri, fS0, fT0);
        fR0 = 1.0f;
        if (fSqrDist0 < fSqrDist)
        {
            fSqrDist = fSqrDist0;
            fR = fR0;
            fS = fS0;
            fT = fT0;
        }
    }

    return fSqrDist;
}

#include "NiParallelogramDistance.inl"
