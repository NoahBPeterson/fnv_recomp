#include "NiTriBoxVector.h"

// @fnv 0x00ea2190
bool __cdecl NiBoxBV_BoxTriTestIntersect(float fTime, NiBoundingVolume& volume, const NiPoint3& velocity,
    const NiPoint3& a, const NiPoint3& b, const NiPoint3& c, const NiPoint3& triVelocity)
{
    const auto& box = static_cast<const NiBoxBV&>(volume).m_kBox;
    const TriBoxVector A[] = {BoxVector(box.m_akAxis[0]), BoxVector(box.m_akAxis[1]), BoxVector(box.m_akAxis[2])};
    const float* extA = box.m_afExtent;
    const TriBoxVector kV0 = BoxVector(velocity), kV1 = BoxVector(triVelocity);
    const TriBoxVector kVert0 = BoxVector(a), kVert1 = BoxVector(b), kVert2 = BoxVector(c);

    // Compute relative velocity of triangle with respect to box so that box
    // may as well be stationary.
    TriBoxVector W = kV1 - kV0;

    TriBoxVector D;
    TriBoxVector E[2];
    TriBoxVector N;
    E[0] = kVert1 - kVert0;
    E[1] = kVert2 - kVert0;
    N = E[0].Cross(E[1]);
    D = kVert0 - BoxVector(box.m_kCenter);

    // axis C + t*N
    float A0dN = A[0].Dot(N);
    float A1dN = A[1].Dot(N);
    float A2dN = A[2].Dot(N);
    float R = TriBoxAbs(extA[0] * A0dN) + TriBoxAbs(extA[1] * A1dN) + TriBoxAbs(extA[2] * A2dN);
    float NdD = N.Dot(D);
    {
        if ((NdD) > (R))
        {
            if ((NdD) + ((fTime) * (N).Dot(W)) > (R))
                return false;
        }
        else if ((NdD) < -(R))
        {
            if ((NdD) + ((fTime) * (N).Dot(W)) < -(R))
                return false;
        }
    };

    // axis C + t*A0
    float A0dD = A[0].Dot(D);
    float A0dE0 = A[0].Dot(E[0]);
    float A0dE1 = A[0].Dot(E[1]);
    float A0dW = A[0].Dot(W);
    {
        if ((A0dD) > (extA[0]))
        {
            float min;
            if ((A0dE0) > 0.0f)
            {
                if ((A0dE1) >= 0.0f)
                {
                    if ((A0dD) + ((fTime) * (A0dW)) > (extA[0]))
                        return false;
                }
                else
                {
                    min = (A0dD) + (A0dE1);
                    if ((min > (extA[0])) && (min + ((fTime) * (A0dW)) > (extA[0])))
                        return false;
                }
            }
            else if ((A0dE1) <= (A0dE0))
            {
                min = (A0dD) + (A0dE1);
                if ((min > (extA[0])) && (min + ((fTime) * (A0dW)) > (extA[0])))
                    return false;
            }
            else
            {
                min = (A0dD) + (A0dE0);
                if ((min > (extA[0])) && (min + ((fTime) * (A0dW)) > (extA[0])))
                    return false;
            }
        }
        else if ((A0dD) < -(extA[0]))
        {
            float max;
            if ((A0dE0) <= 0.0f)
            {
                if ((A0dE1) <= 0.0f)
                {
                    if ((A0dD) + ((fTime) * (A0dW)) < -(extA[0]))
                        return false;
                }
                else
                {
                    max = (A0dD) + (A0dE1);
                    if ((max < -(extA[0])) && (max + ((fTime) * (A0dW)) < -(extA[0])))
                        return false;
                }
            }
            else if ((A0dE1) >= (A0dE0))
            {
                max = (A0dD) + (A0dE1);
                if ((max < -(extA[0])) && (max + ((fTime) * (A0dW)) < -(extA[0])))
                    return false;
            }
            else
            {
                max = (A0dD) + (A0dE0);
                if ((max < -(extA[0])) && (max + ((fTime) * (A0dW)) < -(extA[0])))
                    return false;
            }
        }
    };

    // axis C + t*A1
    float A1dD = A[1].Dot(D);
    float A1dE0 = A[1].Dot(E[0]);
    float A1dE1 = A[1].Dot(E[1]);
    float A1dW = A[1].Dot(W);
    {
        if ((A1dD) > (extA[1]))
        {
            float min;
            if ((A1dE0) > 0.0f)
            {
                if ((A1dE1) >= 0.0f)
                {
                    if ((A1dD) + ((fTime) * (A1dW)) > (extA[1]))
                        return false;
                }
                else
                {
                    min = (A1dD) + (A1dE1);
                    if ((min > (extA[1])) && (min + ((fTime) * (A1dW)) > (extA[1])))
                        return false;
                }
            }
            else if ((A1dE1) <= (A1dE0))
            {
                min = (A1dD) + (A1dE1);
                if ((min > (extA[1])) &&
                    (min + ((fTime) * (A1dW)) > (extA[1])))
                    return false;
            }
            else
            {
                min = (A1dD) + (A1dE0);
                if ((min > (extA[1])) &&
                    (min + ((fTime) * (A1dW)) > (extA[1])))
                    return false;
            }
        }
        else if ((A1dD) < -(extA[1]))
        {
            float max;
            if ((A1dE0) <= 0.0f)
            {
                if ((A1dE1) <= 0.0f)
                {
                    if ((A1dD) + ((fTime) * (A1dW)) < -(extA[1]))
                        return false;
                }
                else
                {
                    max = (A1dD) + (A1dE1);
                    if ((max < -(extA[1])) && (max + ((fTime) * (A1dW)) < -(extA[1])))
                        return false;
                }
            }
            else if ((A1dE1) >= (A1dE0))
            {
                max = (A1dD) + (A1dE1);
                if ((max < -(extA[1])) && (max + ((fTime) * (A1dW)) < -(extA[1])))
                    return false;
            }
            else
            {
                max = (A1dD) + (A1dE0);
                if ((max < -(extA[1])) && (max + ((fTime) * (A1dW)) < -(extA[1])))
                    return false;
            }
        }
    };

    // axis C + t*A2
    float A2dD = A[2].Dot(D);
    float A2dE0 = A[2].Dot(E[0]);
    float A2dE1 = A[2].Dot(E[1]);
    float A2dW = A[2].Dot(W);
    {
        if ((A2dD) > (extA[2]))
        {
            float min;
            if ((A2dE0) > 0.0f)
            {
                if ((A2dE1) >= 0.0f)
                {
                    if ((A2dD) + ((fTime) * (A2dW)) > (extA[2]))
                        return false;
                }
                else
                {
                    min = (A2dD) + (A2dE1);
                    if ((min > (extA[2])) && (min + ((fTime) * (A2dW)) > (extA[2])))
                        return false;
                }
            }
            else if ((A2dE1) <= (A2dE0))
            {
                min = (A2dD) + (A2dE1);
                if ((min > (extA[2])) && (min + ((fTime) * (A2dW)) > (extA[2])))
                    return false;
            }
            else
            {
                min = (A2dD) + (A2dE0);
                if ((min > (extA[2])) && (min + ((fTime) * (A2dW)) > (extA[2])))
                    return false;
            }
        }
        else if ((A2dD) < -(extA[2]))
        {
            float max;
            if ((A2dE0) <= 0.0f)
            {
                if ((A2dE1) <= 0.0f)
                {
                    if ((A2dD) + ((fTime) * (A2dW)) < -(extA[2]))
                        return false;
                }
                else
                {
                    max = (A2dD) + (A2dE1);
                    if ((max < -(extA[2])) && (max + ((fTime) * (A2dW)) < -(extA[2])))
                        return false;
                }
            }
            else if ((A2dE1) >= (A2dE0))
            {
                max = (A2dD) + (A2dE1);
                if ((max < -(extA[2])) && (max + ((fTime) * (A2dW)) < -(extA[2])))
                    return false;
            }
            else
            {
                max = (A2dD) + (A2dE0);
                if ((max < -(extA[2])) && (max + ((fTime) * (A2dW)) < -(extA[2])))
                    return false;
            }
        }
    };

    // axis C + t*A0xE0
    TriBoxVector A0xE0;
    A0xE0 = A[0].Cross(E[0]);
    float A0xE0dD = A0xE0.Dot(D);
    float A0xE0dW = A0xE0.Dot(W);
    R = TriBoxAbs(extA[1] * A2dE0) + TriBoxAbs(extA[2] * A1dE0);
    {
        if ((A0xE0dD) > (R))
        {
            if ((A0dN) >= 0.0f)
            {
                if ((A0xE0dD) + ((fTime) * (A0xE0dW)) > (R))
                    return false;
            }
            else
            {
                float min = (A0xE0dD) + (A0dN);
                if ((min > (R)) && (min + ((fTime) * (A0xE0dW)) > (R)))
                    return false;
            }
        }
        else if ((A0xE0dD) < -(R))
        {
            if ((A0dN) <= 0.0f)
            {
                if ((A0xE0dD) + ((fTime) * (A0xE0dW)) < -(R))
                    return false;
            }
            else
            {
                float max = (A0xE0dD) + (A0dN);
                if ((max < -(R)) && (max + ((fTime) * (A0xE0dW)) < -(R)))
                    return false;
            }
        }
    };

    // axis C + t*A0xE1
    TriBoxVector A0xE1;
    A0xE1 = A[0].Cross(E[1]);
    float A0xE1dD = A0xE1.Dot(D);
    float A0xE1dW = A0xE1.Dot(W);
    R = TriBoxAbs(extA[2] * A1dE1) + TriBoxAbs(extA[1] * A2dE1);
    {
        if ((A0xE1dD) > (R))
        {
            if ((-A0dN) >= 0.0f)
            {
                if ((A0xE1dD) + ((fTime) * (A0xE1dW)) > (R))
                    return false;
            }
            else
            {
                float min = (A0xE1dD) + (-A0dN);
                if ((min > (R)) && (min + ((fTime) * (A0xE1dW)) > (R)))
                    return false;
            }
        }
        else if ((A0xE1dD) < -(R))
        {
            if ((-A0dN) <= 0.0f)
            {
                if ((A0xE1dD) + ((fTime) * (A0xE1dW)) < -(R))
                    return false;
            }
            else
            {
                float max = (A0xE1dD) + (-A0dN);
                if ((max < -(R)) && (max + ((fTime) * (A0xE1dW)) < -(R)))
                    return false;
            }
        }
    };

    // axis C + t*A0xE2
    float A1dE2 = A1dE1 - A1dE0;
    float A2dE2 = A2dE1 - A2dE0;
    float A0xE2dD = A0xE1dD - A0xE0dD;
    float A0xE2dW = A0xE1dW - A0xE0dW;
    R = TriBoxAbs(extA[1] * A2dE2) + TriBoxAbs(extA[2] * A1dE2);
    {
        if ((A0xE2dD) > (R))
        {
            if ((-A0dN) >= 0.0f)
            {
                if ((A0xE2dD) + ((fTime) * (A0xE2dW)) > (R))
                    return false;
            }
            else
            {
                float min = (A0xE2dD) + (-A0dN);
                if ((min > (R)) && (min + ((fTime) * (A0xE2dW)) > (R)))
                    return false;
            }
        }
        else if ((A0xE2dD) < -(R))
        {
            if ((-A0dN) <= 0.0f)
            {
                if ((A0xE2dD) + ((fTime) * (A0xE2dW)) < -(R))
                    return false;
            }
            else
            {
                float max = (A0xE2dD) + (-A0dN);
                if ((max < -(R)) && (max + ((fTime) * (A0xE2dW)) < -(R)))
                    return false;
            }
        }
    };

    // axis C + t*A1xE0
    TriBoxVector A1xE0;
    A1xE0 = A[1].Cross(E[0]);
    float A1xE0dD = A1xE0.Dot(D);
    float A1xE0dW = A1xE0.Dot(W);
    R = TriBoxAbs(extA[0] * A2dE0) + TriBoxAbs(extA[2] * A0dE0);
    {
        if ((A1xE0dD) > (R))
        {
            if ((A1dN) >= 0.0f)
            {
                if ((A1xE0dD) + ((fTime) * (A1xE0dW)) > (R))
                    return false;
            }
            else
            {
                float min = (A1xE0dD) + (A1dN);
                if ((min > (R)) && (min + ((fTime) * (A1xE0dW)) > (R)))
                    return false;
            }
        }
        else if ((A1xE0dD) < -(R))
        {
            if ((A1dN) <= 0.0f)
            {
                if ((A1xE0dD) + ((fTime) * (A1xE0dW)) < -(R))
                    return false;
            }
            else
            {
                float max = (A1xE0dD) + (A1dN);
                if ((max < -(R)) && (max + ((fTime) * (A1xE0dW)) < -(R)))
                    return false;
            }
        }
    };

    // axis C + t*A1xE1
    TriBoxVector A1xE1;
    A1xE1 = A[1].Cross(E[1]);
    float A1xE1dD = A1xE1.Dot(D);
    float A1xE1dW = A1xE1.Dot(W);
    R = TriBoxAbs(extA[0] * A2dE1) + TriBoxAbs(extA[2] * A0dE1);
    {
        if ((A1xE1dD) > (R))
        {
            if ((-A1dN) >= 0.0f)
            {
                if ((A1xE1dD) + ((fTime) * (A1xE1dW)) > (R))
                    return false;
            }
            else
            {
                float min = (A1xE1dD) + (-A1dN);
                if ((min > (R)) && (min + ((fTime) * (A1xE1dW)) > (R)))
                    return false;
            }
        }
        else if ((A1xE1dD) < -(R))
        {
            if ((-A1dN) <= 0.0f)
            {
                if ((A1xE1dD) + ((fTime) * (A1xE1dW)) < -(R))
                    return false;
            }
            else
            {
                float max = (A1xE1dD) + (-A1dN);
                if ((max < -(R)) && (max + ((fTime) * (A1xE1dW)) < -(R)))
                    return false;
            }
        }
    };

    // axis C + t*A1xE2
    float A0dE2 = A0dE1 - A0dE0;
    float A1xE2dD = A1xE1dD - A1xE0dD;
    float A1xE2dW = A1xE1dW - A1xE0dW;
    R = TriBoxAbs(extA[0] * A2dE2) + TriBoxAbs(extA[2] * A0dE2);
    {
        if ((A1xE2dD) > (R))
        {
            if ((-A1dN) >= 0.0f)
            {
                if ((A1xE2dD) + ((fTime) * (A1xE2dW)) > (R))
                    return false;
            }
            else
            {
                float min = (A1xE2dD) + (-A1dN);
                if ((min > (R)) && (min + ((fTime) * (A1xE2dW)) > (R)))
                    return false;
            }
        }
        else if ((A1xE2dD) < -(R))
        {
            if ((-A1dN) <= 0.0f)
            {
                if ((A1xE2dD) + ((fTime) * (A1xE2dW)) < -(R))
                    return false;
            }
            else
            {
                float max = (A1xE2dD) + (-A1dN);
                if ((max < -(R)) && (max + ((fTime) * (A1xE2dW)) < -(R)))
                    return false;
            }
        }
    };

    // axis C + t*A2xE0
    TriBoxVector A2xE0;
    A2xE0 = A[2].Cross(E[0]);
    float A2xE0dD = A2xE0.Dot(D);
    float A2xE0dW = A2xE0.Dot(W);
    R = TriBoxAbs(extA[0] * A1dE0) + TriBoxAbs(extA[1] * A0dE0);
    {
        if ((A2xE0dD) > (R))
        {
            if ((A2dN) >= 0.0f)
            {
                if ((A2xE0dD) + ((fTime) * (A2xE0dW)) > (R))
                    return false;
            }
            else
            {
                float min = (A2xE0dD) + (A2dN);
                if ((min > (R)) && (min + ((fTime) * (A2xE0dW)) > (R)))
                    return false;
            }
        }
        else if ((A2xE0dD) < -(R))
        {
            if ((A2dN) <= 0.0f)
            {
                if ((A2xE0dD) + ((fTime) * (A2xE0dW)) < -(R))
                    return false;
            }
            else
            {
                float max = (A2xE0dD) + (A2dN);
                if ((max < -(R)) && (max + ((fTime) * (A2xE0dW)) < -(R)))
                    return false;
            }
        }
    };

    // axis C + t*A2xE1
    TriBoxVector A2xE1;
    A2xE1 = A[2].Cross(E[1]);
    float A2xE1dD = A2xE1.Dot(D);
    float A2xE1dW = A2xE1.Dot(W);
    R = TriBoxAbs(extA[0] * A1dE1) + TriBoxAbs(extA[1] * A0dE1);
    {
        if ((A2xE1dD) > (R))
        {
            if ((-A2dN) >= 0.0f)
            {
                if ((A2xE1dD) + ((fTime) * (A2xE1dW)) > (R))
                    return false;
            }
            else
            {
                float min = (A2xE1dD) + (-A2dN);
                if ((min > (R)) && (min + ((fTime) * (A2xE1dW)) > (R)))
                    return false;
            }
        }
        else if ((A2xE1dD) < -(R))
        {
            if ((-A2dN) <= 0.0f)
            {
                if ((A2xE1dD) + ((fTime) * (A2xE1dW)) < -(R))
                    return false;
            }
            else
            {
                float max = (A2xE1dD) + (-A2dN);
                if ((max < -(R)) && (max + ((fTime) * (A2xE1dW)) < -(R)))
                    return false;
            }
        }
    };

    // axis C + t*A2xE2
    float A2xE2dD = A2xE1dD - A2xE0dD;
    float A2xE2dW = A2xE1dW - A2xE0dW;
    R = TriBoxAbs(extA[0] * A1dE2) + TriBoxAbs(extA[1] * A0dE2);
    {
        if ((A2xE2dD) > (R))
        {
            if ((-A2dN) >= 0.0f)
            {
                if ((A2xE2dD) + ((fTime) * (A2xE2dW)) > (R))
                    return false;
            }
            else
            {
                float min = (A2xE2dD) + (-A2dN);
                if ((min > (R)) && (min + ((fTime) * (A2xE2dW)) > (R)))
                    return false;
            }
        }
        else if ((A2xE2dD) < -(R))
        {
            if ((-A2dN) <= 0.0f)
            {
                if ((A2xE2dD) + ((fTime) * (A2xE2dW)) < -(R))
                    return false;
            }
            else
            {
                float max = (A2xE2dD) + (-A2dN);
                if ((max < -(R)) && (max + ((fTime) * (A2xE2dW)) < -(R)))
                    return false;
            }
        }
    };

    return true;
}
