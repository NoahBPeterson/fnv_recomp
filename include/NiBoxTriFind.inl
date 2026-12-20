#include "NiTriBoxVector.h"

// @fnv 0x00ea3d60
// PDB: NiBoxBV::BoxTriFindIntersect. Keep the order of the axis checks:
// an early candidate can change fIntrTime even if a later axis rejects it.
bool __cdecl NiBoxBV_BoxTriFindIntersect(float fTime, NiBoundingVolume& volume, const NiPoint3& velocity,
    const NiPoint3& a, const NiPoint3& b, const NiPoint3& c, const NiPoint3& triVelocity,
    float& fIntrTime, NiPoint3& point, bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    const auto& box = static_cast<const NiBoxBV&>(volume).m_kBox;
    const TriBoxVector axes[] = {BoxVector(box.m_akAxis[0]), BoxVector(box.m_akAxis[1]), BoxVector(box.m_akAxis[2])};
    const TriBoxVector boxCenter = BoxVector(box.m_kCenter);
    const float* pExtents = box.m_afExtent;
    const TriBoxVector kV0 = BoxVector(velocity), kV1 = BoxVector(triVelocity);
    const TriBoxVector kVert0 = BoxVector(a), kVert1 = BoxVector(b), kVert2 = BoxVector(c);
    TriBoxVector kIntrPt;

    TriBoxVector vRelVel = kV1 - kV0;

    TriBoxVector vDelta;
    TriBoxVector vEdge[3];
    TriBoxVector vTriNormal;
    vEdge[0] = kVert1 - kVert0;
    vEdge[1] = kVert2 - kVert0;
    vTriNormal = vEdge[0].Cross(vEdge[1]);
    vDelta = kVert0 - boxCenter;

    unsigned int hitAxis = 0;
    unsigned int hitEdge = 0;
    int side = 0;
    fIntrTime = 0.0f;
    int i;

    float axN[3];
    axN[0] = axes[0].Dot(vTriNormal);
    axN[1] = axes[1].Dot(vTriNormal);
    axN[2] = axes[2].Dot(vTriNormal);
    float radius =
        (pExtents[0] * TriBoxAbs(axN[0])) + (pExtents[1] * TriBoxAbs(axN[1])) + (pExtents[2] * TriBoxAbs(axN[2]));
    float fNDot = vTriNormal.Dot(vDelta);
    {
        float t, nW;
        if ((fNDot) > (radius))
        {
            nW = (vTriNormal).Dot(vRelVel);
            if ((fNDot) + ((fTime)*nW) > (radius))
                return false;
            t = ((radius) - (fNDot)) / nW;
            if (t > (fIntrTime))
            {
                (fIntrTime) = t;
                (hitAxis) = (1);
                (side) = 1;
            }
        }
        else if ((fNDot) < -(radius))
        {
            nW = (vTriNormal).Dot(vRelVel);
            if ((fNDot) + ((fTime)*nW) < -(radius))
                return false;
            t = -((radius) + (fNDot)) / nW;
            if (t > (fIntrTime))
            {
                (fIntrTime) = t;
                (hitAxis) = (1);
                (side) = -1;
            }
        }
    }
    float axD[3];
    float axE[3][3];

    for (i = 0; i < 3; i++)
    {

        axD[i] = axes[i].Dot(vDelta);
        axE[i][0] = axes[i].Dot(vEdge[0]);
        axE[i][1] = axes[i].Dot(vEdge[1]);
        float axW = axes[i].Dot(vRelVel);
        {
            float t;
            if ((axD[i]) > (pExtents[i]))
            {
                float lo;
                if ((axE[i][0]) > 0.0f)
                {
                    if ((axE[i][1]) >= 0.0f)
                    {
                        if ((axD[i]) + ((fTime) * (axW)) > (pExtents[i]))
                            return false;
                        t = ((pExtents[i]) - (axD[i])) / (axW);
                        if (t > (fIntrTime))
                        {
                            (fIntrTime) = t;
                            (hitAxis) = (i + 2);
                            (hitEdge) = 0;
                            (side) = 1;
                        }
                    }
                    else
                    {
                        lo = (axD[i]) + (axE[i][1]);
                        if (lo > (pExtents[i]))
                        {
                            if (lo + ((fTime) * (axW)) > (pExtents[i]))
                                return false;
                            t = ((pExtents[i]) - lo) / (axW);
                            if (t > (fIntrTime))
                            {
                                (fIntrTime) = t;
                                (hitAxis) = (i + 2);
                                (hitEdge) = 2;
                                (side) = 1;
                            }
                        }
                    }
                }
                else if ((axE[i][1]) <= (axE[i][0]))
                {
                    lo = (axD[i]) + (axE[i][1]);
                    if (lo > (pExtents[i]))
                    {
                        if (lo + ((fTime) * (axW)) > (pExtents[i]))
                            return false;
                        t = ((pExtents[i]) - lo) / (axW);
                        if (t > (fIntrTime))
                        {
                            (fIntrTime) = t;
                            (hitAxis) = (i + 2);
                            (hitEdge) = 2;
                            (side) = 1;
                        }
                    }
                }
                else
                {
                    lo = (axD[i]) + (axE[i][0]);
                    if (lo > (pExtents[i]))
                    {
                        if (lo + ((fTime) * (axW)) > (pExtents[i]))
                            return false;
                        t = ((pExtents[i]) - lo) / (axW);
                        if (t > (fIntrTime))
                        {
                            (fIntrTime) = t;
                            (hitAxis) = (i + 2);
                            (hitEdge) = 1;
                            (side) = 1;
                        }
                    }
                }
            }
            else if ((axD[i]) < -(pExtents[i]))
            {
                float hi;
                if ((axE[i][0]) <= 0.0f)
                {
                    if ((axE[i][1]) <= 0.0f)
                    {
                        if ((axD[i]) + ((fTime) * (axW)) < -(pExtents[i]))
                            return false;
                        t = -((pExtents[i]) + (axD[i])) / (axW);
                        if (t > (fIntrTime))
                        {
                            (fIntrTime) = t;
                            (hitAxis) = (i + 2);
                            (hitEdge) = 0;
                            (side) = -1;
                        }
                    }
                    else
                    {
                        hi = (axD[i]) + (axE[i][1]);
                        if (hi < -(pExtents[i]))
                        {
                            if (hi + ((fTime) * (axW)) < -(pExtents[i]))
                                return false;
                            t = -((pExtents[i]) + hi) / (axW);
                            if (t > (fIntrTime))
                            {
                                (fIntrTime) = t;
                                (hitAxis) = (i + 2);
                                (hitEdge) = 2;
                                (side) = -1;
                            }
                        }
                    }
                }
                else if ((axE[i][1]) >= (axE[i][0]))
                {
                    hi = (axD[i]) + (axE[i][1]);
                    if (hi < -(pExtents[i]))
                    {
                        if (hi + ((fTime) * (axW)) < -(pExtents[i]))
                            return false;
                        t = -((pExtents[i]) + hi) / (axW);
                        if (t > (fIntrTime))
                        {
                            (fIntrTime) = t;
                            (hitAxis) = (i + 2);
                            (hitEdge) = 2;
                            (side) = -1;
                        }
                    }
                }
                else
                {
                    hi = (axD[i]) + (axE[i][0]);
                    if (hi < -(pExtents[i]))
                    {
                        if (hi + ((fTime) * (axW)) < -(pExtents[i]))
                            return false;
                        t = -((pExtents[i]) + hi) / (axW);
                        if (t > (fIntrTime))
                        {
                            (fIntrTime) = t;
                            (hitAxis) = (i + 2);
                            (hitEdge) = 1;
                            (side) = -1;
                        }
                    }
                }
            }
        }
    }

    TriBoxVector vC00;
    vC00 = axes[0].Cross(vEdge[0]);
    float fC00Dot = vC00.Dot(vDelta);
    float fC00Vel = vC00.Dot(vRelVel);
    radius = (pExtents[1] * (float)fabs(axE[2][0])) + (pExtents[2] * TriBoxAbs(axE[1][0]));
    {
        float t;
        if ((fC00Dot) > (radius))
        {
            if ((axN[0]) >= 0.0f)
            {
                if ((fC00Dot) + ((fTime) * (fC00Vel)) > (radius))
                    return false;
                t = ((radius) - (fC00Dot)) / (fC00Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (5);
                    (hitEdge) = 0;
                    (side) = 1;
                }
            }
            else
            {
                float lo = (fC00Dot) + (axN[0]);
                if (lo > (radius))
                {
                    if (lo + ((fTime) * (fC00Vel)) > (radius))
                        return false;
                    t = ((radius)-lo) / (fC00Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (5);
                        (hitEdge) = 1;
                        (side) = 1;
                    }
                }
            }
        }
        else if ((fC00Dot) < -(radius))
        {
            if ((axN[0]) <= 0.0f)
            {
                if ((fC00Dot) + ((fTime) * (fC00Vel)) < -(radius))
                    return false;
                t = -((radius) + (fC00Dot)) / (fC00Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (5);
                    (hitEdge) = 0;
                    (side) = -1;
                }
            }
            else
            {
                float hi = (fC00Dot) + (axN[0]);
                if (hi < -(radius))
                {
                    if (hi + ((fTime) * (fC00Vel)) < -(radius))
                        return false;
                    t = -((radius) + hi) / (fC00Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (5);
                        (hitEdge) = 1;
                        (side) = -1;
                    }
                }
            }
        }
    }
    TriBoxVector vC01;
    vC01 = axes[0].Cross(vEdge[1]);
    float fC01Dot = vC01.Dot(vDelta);
    float fC01Vel = vC01.Dot(vRelVel);
    radius = (pExtents[1] * (float)fabs(axE[2][1])) + (pExtents[2] * TriBoxAbs(axE[1][1]));
    {
        float t;
        if ((fC01Dot) > (radius))
        {
            if ((-axN[0]) >= 0.0f)
            {
                if ((fC01Dot) + ((fTime) * (fC01Vel)) > (radius))
                    return false;
                t = ((radius) - (fC01Dot)) / (fC01Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (6);
                    (hitEdge) = 0;
                    (side) = 1;
                }
            }
            else
            {
                float lo = (fC01Dot) + (-axN[0]);
                if (lo > (radius))
                {
                    if (lo + ((fTime) * (fC01Vel)) > (radius))
                        return false;
                    t = ((radius)-lo) / (fC01Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (6);
                        (hitEdge) = 1;
                        (side) = 1;
                    }
                }
            }
        }
        else if ((fC01Dot) < -(radius))
        {
            if ((-axN[0]) <= 0.0f)
            {
                if ((fC01Dot) + ((fTime) * (fC01Vel)) < -(radius))
                    return false;
                t = -((radius) + (fC01Dot)) / (fC01Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (6);
                    (hitEdge) = 0;
                    (side) = -1;
                }
            }
            else
            {
                float hi = (fC01Dot) + (-axN[0]);
                if (hi < -(radius))
                {
                    if (hi + ((fTime) * (fC01Vel)) < -(radius))
                        return false;
                    t = -((radius) + hi) / (fC01Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (6);
                        (hitEdge) = 1;
                        (side) = -1;
                    }
                }
            }
        }
    }
    axE[1][2] = axE[1][1] - axE[1][0];
    axE[2][2] = axE[2][1] - axE[2][0];
    float fC02Dot = fC01Dot - fC00Dot;
    float fC02Vel = fC01Vel - fC00Vel;
    radius = (pExtents[1] * (float)fabs(axE[2][2])) + (pExtents[2] * TriBoxAbs(axE[1][2]));
    {
        float t;
        if ((fC02Dot) > (radius))
        {
            if ((-axN[0]) >= 0.0f)
            {
                if ((fC02Dot) + ((fTime) * (fC02Vel)) > (radius))
                    return false;
                t = ((radius) - (fC02Dot)) / (fC02Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (7);
                    (hitEdge) = 0;
                    (side) = 1;
                }
            }
            else
            {
                float lo = (fC02Dot) + (-axN[0]);
                if (lo > (radius))
                {
                    if (lo + ((fTime) * (fC02Vel)) > (radius))
                        return false;
                    t = ((radius)-lo) / (fC02Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (7);
                        (hitEdge) = 1;
                        (side) = 1;
                    }
                }
            }
        }
        else if ((fC02Dot) < -(radius))
        {
            if ((-axN[0]) <= 0.0f)
            {
                if ((fC02Dot) + ((fTime) * (fC02Vel)) < -(radius))
                    return false;
                t = -((radius) + (fC02Dot)) / (fC02Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (7);
                    (hitEdge) = 0;
                    (side) = -1;
                }
            }
            else
            {
                float hi = (fC02Dot) + (-axN[0]);
                if (hi < -(radius))
                {
                    if (hi + ((fTime) * (fC02Vel)) < -(radius))
                        return false;
                    t = -((radius) + hi) / (fC02Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (7);
                        (hitEdge) = 1;
                        (side) = -1;
                    }
                }
            }
        }
    }
    TriBoxVector vC10;
    vC10 = axes[1].Cross(vEdge[0]);
    float fC10Dot = vC10.Dot(vDelta);
    float fC10Vel = vC10.Dot(vRelVel);
    radius = (pExtents[0] * (float)fabs(axE[2][0])) + (pExtents[2] * TriBoxAbs(axE[0][0]));
    {
        float t;
        if ((fC10Dot) > (radius))
        {
            if ((axN[1]) >= 0.0f)
            {
                if ((fC10Dot) + ((fTime) * (fC10Vel)) > (radius))
                    return false;
                t = ((radius) - (fC10Dot)) / (fC10Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (8);
                    (hitEdge) = 0;
                    (side) = 1;
                }
            }
            else
            {
                float lo = (fC10Dot) + (axN[1]);
                if (lo > (radius))
                {
                    if (lo + ((fTime) * (fC10Vel)) > (radius))
                        return false;
                    t = ((radius)-lo) / (fC10Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (8);
                        (hitEdge) = 1;
                        (side) = 1;
                    }
                }
            }
        }
        else if ((fC10Dot) < -(radius))
        {
            if ((axN[1]) <= 0.0f)
            {
                if ((fC10Dot) + ((fTime) * (fC10Vel)) < -(radius))
                    return false;
                t = -((radius) + (fC10Dot)) / (fC10Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (8);
                    (hitEdge) = 0;
                    (side) = -1;
                }
            }
            else
            {
                float hi = (fC10Dot) + (axN[1]);
                if (hi < -(radius))
                {
                    if (hi + ((fTime) * (fC10Vel)) < -(radius))
                        return false;
                    t = -((radius) + hi) / (fC10Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (8);
                        (hitEdge) = 1;
                        (side) = -1;
                    }
                }
            }
        }
    }
    TriBoxVector vC11;
    vC11 = axes[1].Cross(vEdge[1]);
    float fC11Dot = vC11.Dot(vDelta);
    float fC11Vel = vC11.Dot(vRelVel);
    radius = (pExtents[0] * (float)fabs(axE[2][1])) + (pExtents[2] * TriBoxAbs(axE[0][1]));
    {
        float t;
        if ((fC11Dot) > (radius))
        {
            if ((-axN[1]) >= 0.0f)
            {
                if ((fC11Dot) + ((fTime) * (fC11Vel)) > (radius))
                    return false;
                t = ((radius) - (fC11Dot)) / (fC11Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (9);
                    (hitEdge) = 0;
                    (side) = 1;
                }
            }
            else
            {
                float lo = (fC11Dot) + (-axN[1]);
                if (lo > (radius))
                {
                    if (lo + ((fTime) * (fC11Vel)) > (radius))
                        return false;
                    t = ((radius)-lo) / (fC11Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (9);
                        (hitEdge) = 1;
                        (side) = 1;
                    }
                }
            }
        }
        else if ((fC11Dot) < -(radius))
        {
            if ((-axN[1]) <= 0.0f)
            {
                if ((fC11Dot) + ((fTime) * (fC11Vel)) < -(radius))
                    return false;
                t = -((radius) + (fC11Dot)) / (fC11Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (9);
                    (hitEdge) = 0;
                    (side) = -1;
                }
            }
            else
            {
                float hi = (fC11Dot) + (-axN[1]);
                if (hi < -(radius))
                {
                    if (hi + ((fTime) * (fC11Vel)) < -(radius))
                        return false;
                    t = -((radius) + hi) / (fC11Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (9);
                        (hitEdge) = 1;
                        (side) = -1;
                    }
                }
            }
        }
    }
    axE[0][2] = axE[0][1] - axE[0][0];
    float fC12Dot = fC11Dot - fC10Dot;
    float fC12Vel = fC11Vel - fC10Vel;
    radius = (pExtents[0] * (float)fabs(axE[2][2])) + (pExtents[2] * TriBoxAbs(axE[0][2]));
    {
        float t;
        if ((fC12Dot) > (radius))
        {
            if ((-axN[1]) >= 0.0f)
            {
                if ((fC12Dot) + ((fTime) * (fC12Vel)) > (radius))
                    return false;
                t = ((radius) - (fC12Dot)) / (fC12Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (10);
                    (hitEdge) = 0;
                    (side) = 1;
                }
            }
            else
            {
                float lo = (fC12Dot) + (-axN[1]);
                if (lo > (radius))
                {
                    if (lo + ((fTime) * (fC12Vel)) > (radius))
                        return false;
                    t = ((radius)-lo) / (fC12Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (10);
                        (hitEdge) = 1;
                        (side) = 1;
                    }
                }
            }
        }
        else if ((fC12Dot) < -(radius))
        {
            if ((-axN[1]) <= 0.0f)
            {
                if ((fC12Dot) + ((fTime) * (fC12Vel)) < -(radius))
                    return false;
                t = -((radius) + (fC12Dot)) / (fC12Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (10);
                    (hitEdge) = 0;
                    (side) = -1;
                }
            }
            else
            {
                float hi = (fC12Dot) + (-axN[1]);
                if (hi < -(radius))
                {
                    if (hi + ((fTime) * (fC12Vel)) < -(radius))
                        return false;
                    t = -((radius) + hi) / (fC12Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (10);
                        (hitEdge) = 1;
                        (side) = -1;
                    }
                }
            }
        }
    }
    TriBoxVector vC20;
    vC20 = axes[2].Cross(vEdge[0]);
    float fC20Dot = vC20.Dot(vDelta);
    float fC20Vel = vC20.Dot(vRelVel);
    radius = (pExtents[0] * (float)fabs(axE[1][0])) + (pExtents[1] * TriBoxAbs(axE[0][0]));
    {
        float t;
        if ((fC20Dot) > (radius))
        {
            if ((axN[2]) >= 0.0f)
            {
                if ((fC20Dot) + ((fTime) * (fC20Vel)) > (radius))
                    return false;
                t = ((radius) - (fC20Dot)) / (fC20Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (11);
                    (hitEdge) = 0;
                    (side) = 1;
                }
            }
            else
            {
                float lo = (fC20Dot) + (axN[2]);
                if (lo > (radius))
                {
                    if (lo + ((fTime) * (fC20Vel)) > (radius))
                        return false;
                    t = ((radius)-lo) / (fC20Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (11);
                        (hitEdge) = 1;
                        (side) = 1;
                    }
                }
            }
        }
        else if ((fC20Dot) < -(radius))
        {
            if ((axN[2]) <= 0.0f)
            {
                if ((fC20Dot) + ((fTime) * (fC20Vel)) < -(radius))
                    return false;
                t = -((radius) + (fC20Dot)) / (fC20Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (11);
                    (hitEdge) = 0;
                    (side) = -1;
                }
            }
            else
            {
                float hi = (fC20Dot) + (axN[2]);
                if (hi < -(radius))
                {
                    if (hi + ((fTime) * (fC20Vel)) < -(radius))
                        return false;
                    t = -((radius) + hi) / (fC20Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (11);
                        (hitEdge) = 1;
                        (side) = -1;
                    }
                }
            }
        }
    }
    TriBoxVector vC21;
    vC21 = axes[2].Cross(vEdge[1]);
    float fC21Dot = vC21.Dot(vDelta);
    float fC21Vel = vC21.Dot(vRelVel);
    radius = (pExtents[0] * (float)fabs(axE[1][1])) + (pExtents[1] * TriBoxAbs(axE[0][1]));
    {
        float t;
        if ((fC21Dot) > (radius))
        {
            if ((-axN[2]) >= 0.0f)
            {
                if ((fC21Dot) + ((fTime) * (fC21Vel)) > (radius))
                    return false;
                t = ((radius) - (fC21Dot)) / (fC21Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (12);
                    (hitEdge) = 0;
                    (side) = 1;
                }
            }
            else
            {
                float lo = (fC21Dot) + (-axN[2]);
                if (lo > (radius))
                {
                    if (lo + ((fTime) * (fC21Vel)) > (radius))
                        return false;
                    t = ((radius)-lo) / (fC21Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (12);
                        (hitEdge) = 1;
                        (side) = 1;
                    }
                }
            }
        }
        else if ((fC21Dot) < -(radius))
        {
            if ((-axN[2]) <= 0.0f)
            {
                if ((fC21Dot) + ((fTime) * (fC21Vel)) < -(radius))
                    return false;
                t = -((radius) + (fC21Dot)) / (fC21Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (12);
                    (hitEdge) = 0;
                    (side) = -1;
                }
            }
            else
            {
                float hi = (fC21Dot) + (-axN[2]);
                if (hi < -(radius))
                {
                    if (hi + ((fTime) * (fC21Vel)) < -(radius))
                        return false;
                    t = -((radius) + hi) / (fC21Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (12);
                        (hitEdge) = 1;
                        (side) = -1;
                    }
                }
            }
        }
    }
    float fC22Dot = fC21Dot - fC20Dot;
    float fC22Vel = fC21Vel - fC20Vel;
    radius = (pExtents[0] * (float)fabs(axE[1][2])) + (pExtents[1] * TriBoxAbs(axE[0][2]));
    {
        float t;
        if ((fC22Dot) > (radius))
        {
            if ((-axN[2]) >= 0.0f)
            {
                if ((fC22Dot) + ((fTime) * (fC22Vel)) > (radius))
                    return false;
                t = ((radius) - (fC22Dot)) / (fC22Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (13);
                    (hitEdge) = 0;
                    (side) = 1;
                }
            }
            else
            {
                float lo = (fC22Dot) + (-axN[2]);
                if (lo > (radius))
                {
                    if (lo + ((fTime) * (fC22Vel)) > (radius))
                        return false;
                    t = ((radius)-lo) / (fC22Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (13);
                        (hitEdge) = 1;
                        (side) = 1;
                    }
                }
            }
        }
        else if ((fC22Dot) < -(radius))
        {
            if ((-axN[2]) <= 0.0f)
            {
                if ((fC22Dot) + ((fTime) * (fC22Vel)) < -(radius))
                    return false;
                t = -((radius) + (fC22Dot)) / (fC22Vel);
                if (t > (fIntrTime))
                {
                    (fIntrTime) = t;
                    (hitAxis) = (13);
                    (hitEdge) = 0;
                    (side) = -1;
                }
            }
            else
            {
                float hi = (fC22Dot) + (-axN[2]);
                if (hi < -(radius))
                {
                    if (hi + ((fTime) * (fC22Vel)) < -(radius))
                        return false;
                    t = -((radius) + hi) / (fC22Vel);
                    if (t > (fIntrTime))
                    {
                        (fIntrTime) = t;
                        (hitAxis) = (13);
                        (hitEdge) = 1;
                        (side) = -1;
                    }
                }
            }
        }
    }
    float x[3];
    float fNumerator;
    float nDotDE[3];
    float nDotAE[3][3];
    TriBoxVector vDCrossE[3];
    TriBoxVector vC02;
    TriBoxVector vC12;
    TriBoxVector vC22;

    switch (hitAxis)
    {
    case 0: {

        constexpr float fOneThird = 1.0f / 3.0f;
        kIntrPt = ScaledBoxVector(0.5f, ScaledBoxVector(fOneThird, kVert0 + kVert1 + kVert2) + boxCenter);
        break;
    }
    case 1: {
        {
            if ((axN[0]) > 0.0f)
                (x[0]) = (side) * (pExtents[0]);
            else if ((axN[0]) < 0.0f)
                (x[0]) = -(side) * (pExtents[0]);
            else
                (x[0]) = 0.0f;
        }
        {
            if ((axN[1]) > 0.0f)
                (x[1]) = (side) * (pExtents[1]);
            else if ((axN[1]) < 0.0f)
                (x[1]) = -(side) * (pExtents[1]);
            else
                (x[1]) = 0.0f;
        }
        {
            if ((axN[2]) > 0.0f)
                (x[2]) = (side) * (pExtents[2]);
            else if ((axN[2]) < 0.0f)
                (x[2]) = -(side) * (pExtents[2]);
            else
                (x[2]) = 0.0f;
        }
        {
            const TriBoxVector& center = boxCenter;
            const TriBoxVector* axis = axes;
            for (int k = 0; k < 3; k++)
            {
                (kIntrPt)[k] =
                    center[k] + (fIntrTime) * (kV0)[k] + (x)[0] * axis[0][k] + (x)[1] * axis[1][k] + (x)[2] * axis[2][k];
            }
        }
        break;
    }
    case 2:
    case 3:
    case 4: {
        if (hitEdge == 0)
            kIntrPt = kVert0 + ScaledBoxVector(fIntrTime, kV1);
        else if (hitEdge == 1)
            kIntrPt = kVert0 + ScaledBoxVector(fIntrTime, kV1) + vEdge[0];
        else
            kIntrPt = kVert0 + ScaledBoxVector(fIntrTime, kV1) + vEdge[1];
        break;
    }
    case 5: {
        {
            if ((axE[2][0]) > 0.0f)
                (x[1]) = -(side) * (pExtents[1]);
            else if ((axE[2][0]) < 0.0f)
                (x[1]) = (side) * (pExtents[1]);
            else
                (x[1]) = 0.0f;
        }
        {
            if ((axE[1][0]) > 0.0f)
                (x[2]) = (side) * (pExtents[2]);
            else if ((axE[1][0]) < 0.0f)
                (x[2]) = -(side) * (pExtents[2]);
            else
                (x[2]) = 0.0f;
        }
        vDelta += ScaledBoxVector(fIntrTime, vRelVel);
        vDCrossE[0] = vDelta.Cross(vEdge[0]);
        nDotDE[0] = vC00.Dot(vDCrossE[0]);
        nDotAE[0][0] = vC00.Dot(vC00);
        nDotAE[1][0] = vC00.Dot(vC10);
        nDotAE[2][0] = vC00.Dot(vC20);
        fNumerator = nDotDE[0] - (nDotAE[1][0] * x[1]) - (nDotAE[2][0] * x[2]);
        if (hitEdge == 0)
            x[0] = fNumerator / nDotAE[0][0];
        else
            x[0] = (fNumerator - vC00.Dot(vTriNormal)) / nDotAE[0][0];

        {
            const TriBoxVector& center = boxCenter;
            const TriBoxVector* axis = axes;
            for (int k = 0; k < 3; k++)
            {
                (kIntrPt)[k] =
                    center[k] + (fIntrTime) * (kV0)[k] + (x)[0] * axis[0][k] + (x)[1] * axis[1][k] + (x)[2] * axis[2][k];
            }
        }
        break;
    }
    case 6: {
        {
            if ((axE[2][1]) > 0.0f)
                (x[1]) = -(side) * (pExtents[1]);
            else if ((axE[2][1]) < 0.0f)
                (x[1]) = (side) * (pExtents[1]);
            else
                (x[1]) = 0.0f;
        }
        {
            if ((axE[1][1]) > 0.0f)
                (x[2]) = (side) * (pExtents[2]);
            else if ((axE[1][1]) < 0.0f)
                (x[2]) = -(side) * (pExtents[2]);
            else
                (x[2]) = 0.0f;
        }
        vDelta += ScaledBoxVector(fIntrTime, vRelVel);
        vDCrossE[1] = vDelta.Cross(vEdge[1]);
        nDotDE[1] = vC01.Dot(vDCrossE[1]);
        nDotAE[0][1] = vC01.Dot(vC01);
        nDotAE[1][1] = vC01.Dot(vC11);
        nDotAE[2][1] = vC01.Dot(vC21);
        fNumerator = nDotDE[1] - (nDotAE[1][1] * x[1]) - (nDotAE[2][1] * x[2]);
        if (hitEdge == 0)
            x[0] = fNumerator / nDotAE[0][1];
        else
            x[0] = (fNumerator + vC01.Dot(vTriNormal)) / nDotAE[0][1];

        {
            const TriBoxVector& center = boxCenter;
            const TriBoxVector* axis = axes;
            for (int k = 0; k < 3; k++)
            {
                (kIntrPt)[k] =
                    center[k] + (fIntrTime) * (kV0)[k] + (x)[0] * axis[0][k] + (x)[1] * axis[1][k] + (x)[2] * axis[2][k];
            }
        }
        break;
    }
    case 7: {
        vEdge[2] = vEdge[1] - vEdge[0];
        vC02 = axes[0].Cross(vEdge[2]);
        vC12 = axes[1].Cross(vEdge[2]);
        vC22 = axes[2].Cross(vEdge[2]);

        {
            if ((axE[2][2]) > 0.0f)
                (x[1]) = -(side) * (pExtents[1]);
            else if ((axE[2][2]) < 0.0f)
                (x[1]) = (side) * (pExtents[1]);
            else
                (x[1]) = 0.0f;
        }
        {
            if ((axE[1][2]) > 0.0f)
                (x[2]) = (side) * (pExtents[2]);
            else if ((axE[1][2]) < 0.0f)
                (x[2]) = -(side) * (pExtents[2]);
            else
                (x[2]) = 0.0f;
        }
        vDelta += ScaledBoxVector(fIntrTime, vRelVel);
        vDCrossE[2] = vDelta.Cross(vEdge[2]);
        nDotDE[2] = vC02.Dot(vDCrossE[2]);
        nDotAE[0][2] = vC02.Dot(vC02);
        nDotAE[1][2] = vC02.Dot(vC12);
        nDotAE[2][2] = vC02.Dot(vC22);
        fNumerator = nDotDE[2] - (nDotAE[1][2] * x[1]) - (nDotAE[2][2] * x[2]);
        if (hitEdge == 0)
            x[0] = fNumerator / nDotAE[0][2];
        else
            x[0] = (fNumerator + vC02.Dot(vTriNormal)) / nDotAE[0][2];

        {
            const TriBoxVector& center = boxCenter;
            const TriBoxVector* axis = axes;
            for (int k = 0; k < 3; k++)
            {
                (kIntrPt)[k] =
                    center[k] + (fIntrTime) * (kV0)[k] + (x)[0] * axis[0][k] + (x)[1] * axis[1][k] + (x)[2] * axis[2][k];
            }
        }
        break;
    }
    case 8: {
        {
            if ((axE[2][0]) > 0.0f)
                (x[0]) = (side) * (pExtents[0]);
            else if ((axE[2][0]) < 0.0f)
                (x[0]) = -(side) * (pExtents[0]);
            else
                (x[0]) = 0.0f;
        }
        {
            if ((axE[0][0]) > 0.0f)
                (x[2]) = -(side) * (pExtents[2]);
            else if ((axE[0][0]) < 0.0f)
                (x[2]) = (side) * (pExtents[2]);
            else
                (x[2]) = 0.0f;
        }
        vDelta += ScaledBoxVector(fIntrTime, vRelVel);
        vDCrossE[0] = vDelta.Cross(vEdge[0]);
        nDotDE[0] = vC10.Dot(vDCrossE[0]);
        nDotAE[0][0] = vC10.Dot(vC00);
        nDotAE[1][0] = vC10.Dot(vC10);
        nDotAE[2][0] = vC10.Dot(vC20);
        fNumerator = nDotDE[0] - (nDotAE[0][0] * x[0]) - (nDotAE[2][0] * x[2]);
        if (hitEdge == 0)
            x[1] = fNumerator / nDotAE[1][0];
        else
            x[1] = (fNumerator - vC10.Dot(vTriNormal)) / nDotAE[1][0];

        {
            const TriBoxVector& center = boxCenter;
            const TriBoxVector* axis = axes;
            for (int k = 0; k < 3; k++)
            {
                (kIntrPt)[k] =
                    center[k] + (fIntrTime) * (kV0)[k] + (x)[0] * axis[0][k] + (x)[1] * axis[1][k] + (x)[2] * axis[2][k];
            }
        }
        break;
    }
    case 9: {
        {
            if ((axE[2][1]) > 0.0f)
                (x[0]) = (side) * (pExtents[0]);
            else if ((axE[2][1]) < 0.0f)
                (x[0]) = -(side) * (pExtents[0]);
            else
                (x[0]) = 0.0f;
        }
        {
            if ((axE[0][1]) > 0.0f)
                (x[2]) = -(side) * (pExtents[2]);
            else if ((axE[0][1]) < 0.0f)
                (x[2]) = (side) * (pExtents[2]);
            else
                (x[2]) = 0.0f;
        }
        vDelta += ScaledBoxVector(fIntrTime, vRelVel);
        vDCrossE[1] = vDelta.Cross(vEdge[1]);
        nDotDE[1] = vC11.Dot(vDCrossE[1]);
        nDotAE[0][1] = vC11.Dot(vC01);
        nDotAE[1][1] = vC11.Dot(vC11);
        nDotAE[2][1] = vC11.Dot(vC21);
        fNumerator = nDotDE[1] - (nDotAE[0][1] * x[0]) - (nDotAE[2][1] * x[2]);
        if (hitEdge == 0)
            x[1] = fNumerator / nDotAE[1][1];
        else
            x[1] = (fNumerator + vC11.Dot(vTriNormal)) / nDotAE[1][1];

        {
            const TriBoxVector& center = boxCenter;
            const TriBoxVector* axis = axes;
            for (int k = 0; k < 3; k++)
            {
                (kIntrPt)[k] =
                    center[k] + (fIntrTime) * (kV0)[k] + (x)[0] * axis[0][k] + (x)[1] * axis[1][k] + (x)[2] * axis[2][k];
            }
        }
        break;
    }
    case 10: {
        vEdge[2] = vEdge[1] - vEdge[0];
        vC02 = axes[0].Cross(vEdge[2]);
        vC12 = axes[1].Cross(vEdge[2]);
        vC22 = axes[2].Cross(vEdge[2]);

        {
            if ((axE[2][2]) > 0.0f)
                (x[0]) = (side) * (pExtents[0]);
            else if ((axE[2][2]) < 0.0f)
                (x[0]) = -(side) * (pExtents[0]);
            else
                (x[0]) = 0.0f;
        }
        {
            if ((axE[0][2]) > 0.0f)
                (x[2]) = -(side) * (pExtents[2]);
            else if ((axE[0][2]) < 0.0f)
                (x[2]) = (side) * (pExtents[2]);
            else
                (x[2]) = 0.0f;
        }
        vDelta += ScaledBoxVector(fIntrTime, vRelVel);
        vDCrossE[2] = vDelta.Cross(vEdge[2]);
        nDotDE[2] = vC12.Dot(vDCrossE[2]);
        nDotAE[0][2] = vC12.Dot(vC02);
        nDotAE[1][2] = vC12.Dot(vC12);
        nDotAE[2][2] = vC12.Dot(vC22);
        fNumerator = nDotDE[2] - (nDotAE[0][2] * x[0]) - (nDotAE[2][2] * x[2]);
        if (hitEdge == 0)
            x[1] = fNumerator / nDotAE[1][2];
        else
            x[1] = (fNumerator + vC12.Dot(vTriNormal)) / nDotAE[1][2];

        {
            const TriBoxVector& center = boxCenter;
            const TriBoxVector* axis = axes;
            for (int k = 0; k < 3; k++)
            {
                (kIntrPt)[k] =
                    center[k] + (fIntrTime) * (kV0)[k] + (x)[0] * axis[0][k] + (x)[1] * axis[1][k] + (x)[2] * axis[2][k];
            }
        }
        break;
    }
    case 11: {
        {
            if ((axE[1][0]) > 0.0f)
                (x[0]) = -(side) * (pExtents[0]);
            else if ((axE[1][0]) < 0.0f)
                (x[0]) = (side) * (pExtents[0]);
            else
                (x[0]) = 0.0f;
        }
        {
            if ((axE[0][0]) > 0.0f)
                (x[1]) = (side) * (pExtents[1]);
            else if ((axE[0][0]) < 0.0f)
                (x[1]) = -(side) * (pExtents[1]);
            else
                (x[1]) = 0.0f;
        }
        vDelta += ScaledBoxVector(fIntrTime, vRelVel);
        vDCrossE[0] = vDelta.Cross(vEdge[0]);
        nDotDE[0] = vC20.Dot(vDCrossE[0]);
        nDotAE[0][0] = vC20.Dot(vC00);
        nDotAE[1][0] = vC20.Dot(vC10);
        nDotAE[2][0] = vC20.Dot(vC20);
        fNumerator = nDotDE[0] - (nDotAE[0][0] * x[0]) - (nDotAE[1][0] * x[1]);
        if (hitEdge == 0)
            x[2] = fNumerator / nDotAE[2][0];
        else
            x[2] = (fNumerator - vC20.Dot(vTriNormal)) / nDotAE[2][0];

        {
            const TriBoxVector& center = boxCenter;
            const TriBoxVector* axis = axes;
            for (int k = 0; k < 3; k++)
            {
                (kIntrPt)[k] =
                    center[k] + (fIntrTime) * (kV0)[k] + (x)[0] * axis[0][k] + (x)[1] * axis[1][k] + (x)[2] * axis[2][k];
            }
        }
        break;
    }
    case 12: {
        {
            if ((axE[1][1]) > 0.0f)
                (x[0]) = -(side) * (pExtents[0]);
            else if ((axE[1][1]) < 0.0f)
                (x[0]) = (side) * (pExtents[0]);
            else
                (x[0]) = 0.0f;
        }
        {
            if ((axE[0][1]) > 0.0f)
                (x[1]) = (side) * (pExtents[1]);
            else if ((axE[0][1]) < 0.0f)
                (x[1]) = -(side) * (pExtents[1]);
            else
                (x[1]) = 0.0f;
        }
        vDelta += ScaledBoxVector(fIntrTime, vRelVel);
        vDCrossE[1] = vDelta.Cross(vEdge[1]);
        nDotDE[1] = vC21.Dot(vDCrossE[1]);
        nDotAE[0][1] = vC21.Dot(vC01);
        nDotAE[1][1] = vC21.Dot(vC11);
        nDotAE[2][1] = vC21.Dot(vC21);
        fNumerator = nDotDE[1] - (nDotAE[0][1] * x[0]) - (nDotAE[1][1] * x[1]);
        if (hitEdge == 0)
            x[2] = fNumerator / nDotAE[2][1];
        else
            x[2] = (fNumerator + vC21.Dot(vTriNormal)) / nDotAE[2][1];

        {
            const TriBoxVector& center = boxCenter;
            const TriBoxVector* axis = axes;
            for (int k = 0; k < 3; k++)
            {
                (kIntrPt)[k] =
                    center[k] + (fIntrTime) * (kV0)[k] + (x)[0] * axis[0][k] + (x)[1] * axis[1][k] + (x)[2] * axis[2][k];
            }
        }
        break;
    }
    case 13: {
        vEdge[2] = vEdge[1] - vEdge[0];
        vC02 = axes[0].Cross(vEdge[2]);
        vC12 = axes[1].Cross(vEdge[2]);
        vC22 = axes[2].Cross(vEdge[2]);

        {
            if ((axE[1][2]) > 0.0f)
                (x[0]) = -(side) * (pExtents[0]);
            else if ((axE[1][2]) < 0.0f)
                (x[0]) = (side) * (pExtents[0]);
            else
                (x[0]) = 0.0f;
        }
        {
            if ((axE[0][2]) > 0.0f)
                (x[1]) = (side) * (pExtents[1]);
            else if ((axE[0][2]) < 0.0f)
                (x[1]) = -(side) * (pExtents[1]);
            else
                (x[1]) = 0.0f;
        }
        vDelta += ScaledBoxVector(fIntrTime, vRelVel);
        vDCrossE[2] = vDelta.Cross(vEdge[2]);
        nDotDE[2] = vC22.Dot(vDCrossE[2]);
        nDotAE[0][2] = vC22.Dot(vC02);
        nDotAE[1][2] = vC22.Dot(vC12);
        nDotAE[2][2] = vC22.Dot(vC22);
        fNumerator = nDotDE[2] - (nDotAE[0][2] * x[0]) - (nDotAE[1][2] * x[1]);
        if (hitEdge == 0)
            x[2] = fNumerator / nDotAE[2][2];
        else
            x[2] = (fNumerator + vC22.Dot(vTriNormal)) / nDotAE[2][2];

        {
            const TriBoxVector& center = boxCenter;
            const TriBoxVector* axis = axes;
            for (int k = 0; k < 3; k++)
            {
                (kIntrPt)[k] =
                    center[k] + (fIntrTime) * (kV0)[k] + (x)[0] * axis[0][k] + (x)[1] * axis[1][k] + (x)[2] * axis[2][k];
            }
        }
        break;
    }
    }

    point.x = kIntrPt.x;
    point.y = kIntrPt.y;
    point.z = kIntrPt.z;
    if (calcNormals)
    {
        normal1.x = vTriNormal.x;
        normal1.y = vTriNormal.y;
        normal1.z = vTriNormal.z;
        normal1.Unitize_004a0c10();
        normal0 = normal1;
        normal0 *= -1;
    }
    return true;
}
