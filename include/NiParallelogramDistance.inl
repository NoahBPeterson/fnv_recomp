// Compiled once by nitrigon.cpp, using the same edge helpers as EB1D20.
#include "NiSegmentQueries.h"

// Returns the squared distance from kPnt to the region spanned from m_kStartPoint by m_kPoint1 and m_kPoint2, writing the clamped parameters to fS and fT.
// @fnv 0x00eb6150
// src: GAMEBRYO_LIB 0x00eb6150
float __cdecl PointParallelogramDistance(const NiPoint3& kPnt, const NiParallelogram& kPgm, float& fS, float& fT)
{
    NiPoint3 kDiff = differenceOf(kPgm.m_kStartPoint, kPnt);
    float fA00 = kPgm.m_kPoint1.Dot(kPgm.m_kPoint1);
    float fA01 = kPgm.m_kPoint1.Dot(kPgm.m_kPoint2);
    float fA11 = kPgm.m_kPoint2.Dot(kPgm.m_kPoint2);
    float fB0 = kPgm.m_kPoint1.Dot(kDiff);
    float fB1 = kPgm.m_kPoint2.Dot(kDiff);
    float fC = kDiff.Dot(kDiff);
    float fDet = fA00 * fA11 - fA01 * fA01;
    fDet = (float)fabs(fDet);
    float fTmp;
    if (fDet >= 1e-05f)
    {
        fS = fA01 * fB1 - fA11 * fB0;
        fT = fA01 * fB0 - fA00 * fB1;
        if (fS < 0.0f)
        {
            if (fT < 0.0f)
            {
                if (fB0 < 0.0f)
                {
                    fT = 0.0f;
                    if (-fB0 >= fA00)
                    {
                        fS = 1.0f;
                        float fSqrDist = fA00 + 2.0 * fB0 + fC;
                        return fabsf(fSqrDist);
                    }
                    else
                    {
                        fS = -fB0 / fA00;
                        float fSqrDist = fB0 * fS + fC;
                        return fabsf(fSqrDist);
                    }
                }
                else
                {
                    fS = 0.0f;
                    if (fB1 >= 0.0f)
                    {
                        fT = 0.0f;
                        return fabsf(fC);
                    }
                    else if (-fB1 >= fA11)
                    {
                        fT = 1.0f;
                        float fSqrDist = fA11 + 2.0 * fB1 + fC;
                        return fabsf(fSqrDist);
                    }
                    else
                    {
                        fT = -fB1 / fA11;
                        float fSqrDist = fB1 * fT + fC;
                        return fabsf(fSqrDist);
                    }
                }
            }
            else if (fT <= fDet)
            {
                fS = 0.0f;
                if (fB1 >= 0.0f)
                {
                    fT = 0.0f;
                    return fabsf(fC);
                }
                else if (-fB1 >= fA11)
                {
                    fT = 1.0f;
                    float fSqrDist = fA11 + 2.0 * fB1 + fC;
                    return fabsf(fSqrDist);
                }
                else
                {
                    fT = -fB1 / fA11;
                    float fSqrDist = fB1 * fT + fC;
                    return fabsf(fSqrDist);
                }
            }
            else
            {
                fTmp = fA01 + fB0;
                if (fTmp < 0.0f)
                {
                    fT = 1.0f;
                    if (-fTmp >= fA00)
                    {
                        fS = 1.0f;
                        float fSqrDist = fA00 + fA11 + fC + 2.0 * (fA01 + fB0 + fB1);
                        return fabsf(fSqrDist);
                    }
                    else
                    {
                        fS = -fTmp / fA00;
                        float fSqrDist = fTmp * fS + fA11 + 2.0 * fB1 + fC;
                        return fabsf(fSqrDist);
                    }
                }
                else
                {
                    fS = 0.0f;
                    if (fB1 >= 0.0f)
                    {
                        fT = 0.0f;
                        return fabsf(fC);
                    }
                    else if (-fB1 >= fA11)
                    {
                        fT = 1.0f;
                        float fSqrDist = fA11 + 2.0 * fB1 + fC;
                        return fabsf(fSqrDist);
                    }
                    else
                    {
                        fT = -fB1 / fA11;
                        float fSqrDist = fB1 * fT + fC;
                        return fabsf(fSqrDist);
                    }
                }
            }
        }
        else if (fS <= fDet)
        {
            if (fT < 0.0f)
            {
                fT = 0.0f;
                if (fB0 >= 0.0f)
                {
                    fS = 0.0f;
                    return fabsf(fC);
                }
                else if (-fB0 >= fA00)
                {
                    fS = 1.0f;
                    float fSqrDist = fA00 + 2.0 * fB0 + fC;
                    return fabsf(fSqrDist);
                }
                else
                {
                    fS = -fB0 / fA00;
                    float fSqrDist = fB0 * fS + fC;
                    return fabsf(fSqrDist);
                }
            }
            else if (fT <= fDet)
            {
                float fInvDet = 1.0f / fDet;
                fS *= fInvDet;
                fT *= fInvDet;
                float fSqrDist =
                    fS * (fA00 * fS + fA01 * fT + 2.0 * fB0) + fT * (fA01 * fS + fA11 * fT + 2.0 * fB1) + fC;
                return fabsf(fSqrDist);
            }
            else
            {
                fT = 1.0f;
                fTmp = fA01 + fB0;
                if (fTmp >= 0.0f)
                {
                    fS = 0.0f;
                    float fSqrDist = fA11 + 2.0 * fB1 + fC;
                    return fabsf(fSqrDist);
                }
                else if (-fTmp >= fA00)
                {
                    fS = 1.0f;
                    float fSqrDist = fA00 + fA11 + fC + 2.0 * (fA01 + fB0 + fB1);
                    return fabsf(fSqrDist);
                }
                else
                {
                    fS = -fTmp / fA00;
                    float fSqrDist = fTmp * fS + fA11 + 2.0 * fB1 + fC;
                    return fabsf(fSqrDist);
                }
            }
        }
        else
        {
            if (fT < 0.0f)
            {
                if (-fB0 < fA00)
                {
                    fT = 0.0f;
                    if (fB0 >= 0.0f)
                    {
                        fS = 0.0f;
                        return fabsf(fC);
                    }
                    else
                    {
                        fS = -fB0 / fA00;
                        float fSqrDist = fB0 * fS + fC;
                        return fabsf(fSqrDist);
                    }
                }
                else
                {
                    fS = 1.0f;
                    fTmp = fA01 + fB1;
                    if (fTmp >= 0.0f)
                    {
                        fT = 0.0f;
                        float fSqrDist = fA00 + 2.0 * fB0 + fC;
                        return fabsf(fSqrDist);
                    }
                    else if (-fTmp >= fA11)
                    {
                        fT = 1.0f;
                        float fSqrDist = fA00 + fA11 + fC + 2.0 * (fA01 + fB0 + fB1);
                        return fabsf(fSqrDist);
                    }
                    else
                    {
                        fT = -fTmp / fA11;
                        float fSqrDist = fA00 + fTmp * fT + 2.0 * fB0 + fC;
                        return fabsf(fSqrDist);
                    }
                }
            }
            else if (fT <= fDet)
            {
                fS = 1.0f;
                fTmp = fA01 + fB1;
                if (fTmp >= 0.0f)
                {
                    fT = 0.0f;
                    float fSqrDist = fA00 + 2.0 * fB0 + fC;
                    return fabsf(fSqrDist);
                }
                else if (-fTmp >= fA11)
                {
                    fT = 1.0f;
                    float fSqrDist = fA00 + fA11 + fC + 2.0 * (fA01 + fB0 + fB1);
                    return fabsf(fSqrDist);
                }
                else
                {
                    fT = -fTmp / fA11;
                    float fSqrDist = fA00 + fTmp * fT + 2.0 * fB0 + fC;
                    return fabsf(fSqrDist);
                }
            }
            else
            {
                fTmp = fA01 + fB0;
                if (-fTmp < fA00)
                {
                    fT = 1.0f;
                    if (fTmp >= 0.0f)
                    {
                        fS = 0.0f;
                        float fSqrDist = fA11 + 2.0 * fB1 + fC;
                        return fabsf(fSqrDist);
                    }
                    else
                    {
                        fS = -fTmp / fA00;
                        float fSqrDist = fTmp * fS + fA11 + 2.0 * fB1 + fC;
                        return fabsf(fSqrDist);
                    }
                }
                else
                {
                    fS = 1.0f;
                    fTmp = fA01 + fB1;
                    if (fTmp >= 0.0f)
                    {
                        fT = 0.0f;
                        float fSqrDist = fA00 + 2.0 * fB0 + fC;
                        return fabsf(fSqrDist);
                    }
                    else if (-fTmp >= fA11)
                    {
                        fT = 1.0f;
                        float fSqrDist = fA00 + fA11 + fC + 2.0 * (fA01 + fB0 + fB1);
                        return fabsf(fSqrDist);
                    }
                    else
                    {
                        fT = -fTmp / fA11;
                        float fSqrDist = fA00 + fTmp * fT + 2.0 * fB0 + fC;
                        return fabsf(fSqrDist);
                    }
                }
            }
        }
    }
    NiSegment kSeg;
    kSeg.m_kOrigin = kPgm.m_kStartPoint;
    if (fA00 >= fA11)
    {
        kSeg.m_kDirection = kPgm.m_kPoint1;
        fT = 0.0f;
        return DistanceSquaredToSegment(kPnt, kSeg, fS);
    }
    else
    {
        kSeg.m_kDirection = kPgm.m_kPoint2;
        fS = 0.0f;
        return DistanceSquaredToSegment(kPnt, kSeg, fT);
    }
}

// @fnv 0x00eaff20
// src: GAMEBRYO_LIB 0x00eaff20
// pdb: NiSqrDistance::Compute | NiDistSegPgm.obj | retail, call graph, low
float __cdecl SegmentParallelogramDistance(const NiSegment& kSeg, const NiParallelogram& kPgm, float& fR, float& fS,
                           float& fT)
{
    NiPoint3 kNormal = kPgm.m_kPoint1.Cross(kPgm.m_kPoint2);
    double dDirY = kSeg.m_kDirection.y;
    double dDirX = kSeg.m_kDirection.x;
    double dDirZ = kSeg.m_kDirection.z;
    float fNormalLength = sqrtf(kNormal.x * kNormal.x + kNormal.y * kNormal.y + kNormal.z * kNormal.z);
    float fThreshold =
        (float)(sqrtf((float)(dDirX * dDirX + dDirY * dDirY + dDirZ * dDirZ)) * fNormalLength * (double)1e-05f);
    NiSegment kSegPgm;
    NiPoint3 kPnt;
    float fSqrDist, fSqrDist0, fR0, fS0, fT0;
    if ((float)fabs(kNormal.Dot(kSeg.m_kDirection)) > fThreshold)
    {
        NiPoint3 kDiff = differenceOf(kPgm.m_kStartPoint, kSeg.m_kOrigin);
        float fA00 = kSeg.m_kDirection.Dot(kSeg.m_kDirection);
        float fA01 = -kSeg.m_kDirection.Dot(kPgm.m_kPoint1);
        float fA02 = -kSeg.m_kDirection.Dot(kPgm.m_kPoint2);
        float fA11 = kPgm.m_kPoint1.Dot(kPgm.m_kPoint1);
        float fA12 = kPgm.m_kPoint1.Dot(kPgm.m_kPoint2);
        float fA22 = kPgm.m_kPoint2.Dot(kPgm.m_kPoint2);
        float fB0 = -kDiff.Dot(kSeg.m_kDirection);
        float fB1 = kDiff.Dot(kPgm.m_kPoint1);
        float fB2 = kDiff.Dot(kPgm.m_kPoint2);
        float fCof00 = fA11 * fA22 - fA12 * fA12;
        float fCof01 = fA02 * fA12 - fA01 * fA22;
        float fCof02 = fA01 * fA12 - fA02 * fA11;
        float fDet = fA00 * fCof00 + fA01 * fCof01 + fA02 * fCof02;
        if ((float)fabs(fDet) >= 1e-05f)
        {
            float fCof11 = fA00 * fA22 - fA02 * fA02;
            float fCof12 = fA02 * fA01 - fA00 * fA12;
            float fCof22 = fA00 * fA11 - fA01 * fA01;
            float fInvDet = 1.0f / fDet;
            float fRhs0 = -fB0 * fInvDet;
            float fRhs1 = -fB1 * fInvDet;
            float fRhs2 = -fB2 * fInvDet;
            fR = fCof00 * fRhs0 + fCof01 * fRhs1 + fCof02 * fRhs2;
            fS = fCof01 * fRhs0 + fCof11 * fRhs1 + fCof12 * fRhs2;
            fT = fCof02 * fRhs0 + fCof12 * fRhs1 + fCof22 * fRhs2;
            if (fR < 0.0f)
            {
                if (fS < 0.0f)
                {
                    if (fT < 0.0f)
                    {
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 0.0f;
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist0 = NiSqrDistance_Compute(kSeg, kSegPgm, fR0, fS0);
                        fT0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                        fSqrDist0 = PointParallelogramDistance(kSeg.m_kOrigin, kPgm, fS0, fT0);
                        fR0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                    else if (fT <= 1.0f)
                    {
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 0.0f;
                        fSqrDist0 = PointParallelogramDistance(kSeg.m_kOrigin, kPgm, fS0, fT0);
                        fR0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                    else
                    {
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 0.0f;
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint2);
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist0 = NiSqrDistance_Compute(kSeg, kSegPgm, fR0, fS0);
                        fT0 = 1.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                        fSqrDist0 = PointParallelogramDistance(kSeg.m_kOrigin, kPgm, fS0, fT0);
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
                else if (fS <= 1.0f)
                {
                    if (fT < 0.0f)
                    {
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fS);
                        fT = 0.0f;
                        fSqrDist0 = PointParallelogramDistance(kSeg.m_kOrigin, kPgm, fS0, fT0);
                        fR0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                    else if (fT <= 1.0f)
                    {
                        fSqrDist = PointParallelogramDistance(kSeg.m_kOrigin, kPgm, fS, fT);
                        fR = 0.0f;
                    }
                    else
                    {
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint2);
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fS);
                        fT = 1.0f;
                        fSqrDist0 = PointParallelogramDistance(kSeg.m_kOrigin, kPgm, fS0, fT0);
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
                else
                {
                    if (fT < 0.0f)
                    {
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint1);
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 1.0f;
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist0 = NiSqrDistance_Compute(kSeg, kSegPgm, fR0, fS0);
                        fT0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                        fSqrDist0 = PointParallelogramDistance(kSeg.m_kOrigin, kPgm, fS0, fT0);
                        fR0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                    else if (fT <= 1.0f)
                    {
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint1);
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 1.0f;
                        fSqrDist0 = PointParallelogramDistance(kSeg.m_kOrigin, kPgm, fS0, fT0);
                        fR0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                    else
                    {
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint1);
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 1.0f;
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint2);
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist0 = NiSqrDistance_Compute(kSeg, kSegPgm, fR0, fS0);
                        fT0 = 1.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                        fSqrDist0 = PointParallelogramDistance(kSeg.m_kOrigin, kPgm, fS0, fT0);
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
                if (fS < 0.0f)
                {
                    if (fT < 0.0f)
                    {
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 0.0f;
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist0 = NiSqrDistance_Compute(kSeg, kSegPgm, fR0, fS0);
                        fT0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                    else if (fT <= 1.0f)
                    {
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 0.0f;
                    }
                    else
                    {
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 0.0f;
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint2);
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist0 = NiSqrDistance_Compute(kSeg, kSegPgm, fR0, fS0);
                        fT0 = 1.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                }
                else if (fS <= 1.0f)
                {
                    if (fT < 0.0f)
                    {
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fS);
                        fT = 0.0f;
                    }
                    else if (fT <= 1.0f)
                    {
                        // global minimum is interior
                        fSqrDist = fR * (fA00 * fR + fA01 * fS + fA02 * fT + 2.0 * fB0) +
                                   fS * (fA01 * fR + fA11 * fS + fA12 * fT + 2.0 * fB1) +
                                   fT * (fA02 * fR + fA12 * fS + fA22 * fT + 2.0 * fB2) + kDiff.Dot(kDiff);
                        fSqrDist = (float)fabs(fSqrDist);
                    }
                    else
                    {
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint2);
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fS);
                        fT = 1.0f;
                    }
                }
                else
                {
                    if (fT < 0.0f)
                    {
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint1);
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 1.0f;
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist0 = NiSqrDistance_Compute(kSeg, kSegPgm, fR0, fS0);
                        fT0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                    else if (fT <= 1.0f)
                    {
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint1);
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 1.0f;
                    }
                    else
                    {
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint1);
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 1.0f;
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint2);
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist0 = NiSqrDistance_Compute(kSeg, kSegPgm, fR0, fS0);
                        fT0 = 1.0f;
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
            else
            {
                if (fS < 0.0f)
                {
                    if (fT < 0.0f)
                    {
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 0.0f;
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist0 = NiSqrDistance_Compute(kSeg, kSegPgm, fR0, fS0);
                        fT0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                        kPnt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                        fSqrDist0 = PointParallelogramDistance(kPnt, kPgm, fS0, fT0);
                        fR0 = 1.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                    else if (fT <= 1.0f)
                    {
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 0.0f;
                        fSqrDist0 = PointParallelogramDistance(kSeg.m_kOrigin, kPgm, fS0, fT0);
                        kPnt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                        fSqrDist0 = PointParallelogramDistance(kPnt, kPgm, fS0, fT0);
                        fR0 = 1.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                    else
                    {
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 0.0f;
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint2);
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist0 = NiSqrDistance_Compute(kSeg, kSegPgm, fR0, fS0);
                        fT0 = 1.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                        kPnt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                        fSqrDist0 = PointParallelogramDistance(kPnt, kPgm, fS0, fT0);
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
                else if (fS <= 1.0f)
                {
                    if (fT < 0.0f)
                    {
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fS);
                        fT = 0.0f;
                        kPnt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                        fSqrDist0 = PointParallelogramDistance(kPnt, kPgm, fS0, fT0);
                        fR0 = 1.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                    else if (fT <= 1.0f)
                    {
                        kPnt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                        fSqrDist = PointParallelogramDistance(kPnt, kPgm, fS, fT);
                        fR = 1.0f;
                    }
                    else
                    {
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint2);
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fS);
                        fT = 1.0f;
                        kPnt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                        fSqrDist0 = PointParallelogramDistance(kPnt, kPgm, fS0, fT0);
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
                else
                {
                    if (fT < 0.0f)
                    {
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint1);
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 1.0f;
                        kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist0 = NiSqrDistance_Compute(kSeg, kSegPgm, fR0, fS0);
                        fT0 = 0.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                        kPnt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                        fSqrDist0 = PointParallelogramDistance(kPnt, kPgm, fS0, fT0);
                        fR0 = 1.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                    else if (fT <= 1.0f)
                    {
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint1);
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 1.0f;
                        kPnt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                        fSqrDist0 = PointParallelogramDistance(kPnt, kPgm, fS0, fT0);
                        fR0 = 1.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                    }
                    else
                    {
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint1);
                        kSegPgm.m_kDirection = kPgm.m_kPoint2;
                        fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fT);
                        fS = 1.0f;
                        kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint2);
                        kSegPgm.m_kDirection = kPgm.m_kPoint1;
                        fSqrDist0 = NiSqrDistance_Compute(kSeg, kSegPgm, fR0, fS0);
                        fT0 = 1.0f;
                        if (fSqrDist0 < fSqrDist)
                        {
                            fSqrDist = fSqrDist0;
                            fR = fR0;
                            fS = fS0;
                            fT = fT0;
                        }
                        kPnt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
                        fSqrDist0 = PointParallelogramDistance(kPnt, kPgm, fS0, fT0);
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
    }
    // segment and parallelogram are parallel
    kSegPgm.m_kOrigin = kPgm.m_kStartPoint;
    kSegPgm.m_kDirection = kPgm.m_kPoint1;
    fSqrDist = NiSqrDistance_Compute(kSeg, kSegPgm, fR, fS);
    fT = 0.0f;
    kSegPgm.m_kDirection = kPgm.m_kPoint2;
    fSqrDist0 = NiSqrDistance_Compute(kSeg, kSegPgm, fR0, fT0);
    fS0 = 0.0f;
    if (fSqrDist0 < fSqrDist)
    {
        fSqrDist = fSqrDist0;
        fR = fR0;
        fS = fS0;
        fT = fT0;
    }
    kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint2);
    kSegPgm.m_kDirection = kPgm.m_kPoint1;
    fSqrDist0 = NiSqrDistance_Compute(kSeg, kSegPgm, fR0, fS0);
    fT0 = 1.0f;
    if (fSqrDist0 < fSqrDist)
    {
        fSqrDist = fSqrDist0;
        fR = fR0;
        fS = fS0;
        fT = fT0;
    }
    kSegPgm.m_kOrigin = sumOf(kPgm.m_kStartPoint, kPgm.m_kPoint1);
    kSegPgm.m_kDirection = kPgm.m_kPoint2;
    fSqrDist0 = NiSqrDistance_Compute(kSeg, kSegPgm, fR0, fT0);
    fS0 = 1.0f;
    if (fSqrDist0 < fSqrDist)
    {
        fSqrDist = fSqrDist0;
        fR = fR0;
        fS = fS0;
        fT = fT0;
    }
    fSqrDist0 = PointParallelogramDistance(kSeg.m_kOrigin, kPgm, fS0, fT0);
    fR0 = 0.0f;
    if (fSqrDist0 < fSqrDist)
    {
        fSqrDist = fSqrDist0;
        fR = fR0;
        fS = fS0;
        fT = fT0;
    }
    kPnt = sumOf(kSeg.m_kOrigin, kSeg.m_kDirection);
    fSqrDist0 = PointParallelogramDistance(kPnt, kPgm, fS0, fT0);
    fR0 = 1.0f;
    if (fSqrDist0 < fSqrDist)
    {
        fSqrDist = fSqrDist0;
        fR = fR0;
        fS = fS0;
        fT = fT0;
    }
    return fSqrDist;
}

// @fnv 0x00eb3230
// Triangle against a swept segment, not two triangles. In a tie the
// first edge wins; keep the PC's three triangle then four area edges.
float __cdecl TriangleParallelogramDistance(const NiTrigon& tri, const NiParallelogram& area,
                                            float& u, float& v, float& s, float& t)
{
    NiSegment edge{tri.origin, tri.edge0};
    float best = SegmentParallelogramDistance(edge, area, u, s, t);
    v = 0;
    const auto consider = [&](float d, float a, float b, float c, float e) {
        if (d < best)
        {
            best = d;
            u = a;
            v = b;
            s = c;
            t = e;
        }
    };

    float r, x, y;
    edge.m_kDirection = tri.edge1;
    float d = SegmentParallelogramDistance(edge, area, r, x, y);
    consider(d, 0, r, x, y);
    edge.m_kOrigin = sumOf(tri.origin, tri.edge0);
    edge.m_kDirection = differenceOf(tri.edge1, tri.edge0);
    d = SegmentParallelogramDistance(edge, area, r, x, y);
    consider(d, 1 - r, r, x, y);

    edge = NiSegment{area.m_kStartPoint, area.m_kPoint1};
    d = SegmentTriangleDistance(edge, tri, r, x, y);
    consider(d, x, y, r, 0);
    edge.m_kDirection = area.m_kPoint2;
    d = SegmentTriangleDistance(edge, tri, r, x, y);
    consider(d, x, y, 0, r);
    edge = NiSegment{sumOf(area.m_kStartPoint, area.m_kPoint2), area.m_kPoint1};
    d = SegmentTriangleDistance(edge, tri, r, x, y);
    consider(d, x, y, r, 1);
    edge = NiSegment{sumOf(area.m_kStartPoint, area.m_kPoint1), area.m_kPoint2};
    d = SegmentTriangleDistance(edge, tri, r, x, y);
    consider(d, x, y, 1, r);
    return best;
}
