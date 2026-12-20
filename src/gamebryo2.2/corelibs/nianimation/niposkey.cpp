// gamebryo2.2/corelibs/nianimation/niposkey.cpp: PositionKeyInterpolator (4 functions)

#include "PointStorage.h"
#include "niposkey_decls.h"
#include "../../../../include/NiTrackSampling.h"
#include <cfloat>

// Finds the key interval containing time, interpolates between the lower and upper keys via DAT_011f3ca8[type], updates lastIndex and returns the result.
// @fnv 0x00a27490
// pdb: NiPosKey::GenInterp | NiPosKey.obj | retail, call graph (shared callers), high
// pdb params: fTime, pkKeys, eType, uiNumKeys, uiLastIdx, ucSize
// pdb locals: fLastTime, uiNextIdx, fNormTime, uiNumKeysM1, kResult, interp, fNextTime, uiLastIdxCopy
NiPoint3 PositionKeyInterpolator::InterpolatePosition(float fTime, PositionKeyInterpolator* pkKeys, KeyType eType,
                                                      unsigned int uiNumKeys, unsigned int& uiLastIdx, unsigned char ucSize)
{
    if (uiNumKeys == 1 || fTime == -FLT_MAX)
        return pkKeys->GetPos();

    unsigned int last = uiNumKeys - 1;
    unsigned int lower = uiLastIdx;
    float lowerTime = pkKeys->GetKeyAtIndex(lower, ucSize)->GetTime();
    if (fTime < lowerTime)
    {
        lower = 0;
        lowerTime = pkKeys->GetTime();
    }

    float upperTime = 0.0f;
    unsigned int upper = lower + 1;
    // As on PC, dispatch even when the cached lower key is the last key.
    while (upper <= last)
    {
        upperTime = pkKeys->GetKeyAtIndex(upper, ucSize)->GetTime();
        if (fTime <= upperTime)
            break;
        ++lower;
        lowerTime = upperTime;
        ++upper;
    }

    float normalizedTime = (fTime - lowerTime) / (upperTime - lowerTime);
    NiPoint3 result;
    DAT_011f3ca8[eType](normalizedTime, pkKeys->GetKeyAtIndex(lower, ucSize), pkKeys->GetKeyAtIndex(upper, ucSize), &result);
    uiLastIdx = lower;
    return result;
}

struct A27760Point3
{
    float x;
    float y;
    float z;

    bool operator==(const A27760Point3& pt) const
    {
        return x == pt.x && y == pt.y && z == pt.z;
    }
};

struct A27760Data
{
    int unk00;
    A27760Point3 m_kValue;
};

bool AreFloatsEqual(const A27760Data* pkA, const A27760Data* pkB);

// Returns true when AreFloatsEqual succeeds for both records and their m_kValue points compare equal.
// @fnv 0x00a27760
// pdb: NiPosKey::Equal | NiPosKey.obj | retail, object-file run extension, low
// pdb params: key0, key1
// pdb locals: pos0, pos1
bool AreDataEqual(const A27760Data* pkA, const A27760Data* pkB)
{
    if (!AreFloatsEqual(pkA, pkB))
        return false;
    return pkA->m_kValue == pkB->m_kValue;
}

// @fnv 0x00a276a0
// NiPosKey::GenInterpDefault: equality with either endpoint still goes through GenInterp.
NiPoint3 NiTrackSampling::Position(float time, const void* keys, NiAnimationKey::KeyType type,
                                   unsigned count, unsigned char stride)
{
    if (!count)
        return NiPoint3::ZERO;
    auto* first = static_cast<PositionKeyInterpolator*>(const_cast<void*>(keys));
    if (time < first->GetTime())
        return first->GetPos();
    auto* last = first->GetKeyAtIndex(count - 1, stride);
    if (time > last->GetTime())
        return last->GetPos();

    unsigned cursor = 0;
    return PositionKeyInterpolator::InterpolatePosition(time, first, type, count, cursor, stride);
}

#include <math.h>
extern NiPosInterpFunction DAT_011f3c18[NiAnimationKey::NUMKEYTYPES];
extern NiPosInterpFunction DAT_011f3b88[NiAnimationKey::NUMKEYTYPES];
// The curve helpers hand their results back as plain point storage (copied out through a temporary).
inline PointStorage ScaleCurveVector(const NiPoint3& v, float s)
{
    PointStorage r;
    r.x = s * v.x;
    r.y = s * v.y;
    r.z = s * v.z;
    return r;
}
inline PointStorage CrossCurveVectors(const NiPoint3& a, const NiPoint3& b)
{
    PointStorage r;
    r.x = b.z * a.y - b.y * a.z;
    r.y = b.x * a.z - b.z * a.x;
    r.z = a.x * b.y - b.x * a.y;
    return r;
}
inline PointStorage InitialCrossCurveVectors(const NiPoint3& a, const NiPoint3& b)
{
    PointStorage r;
    double az = a.z;
    r.x = b.z * a.y - b.y * az;
    r.y = b.x * az - b.z * a.x;
    r.z = a.x * b.y - b.x * a.y;
    return r;
}
// Evaluates curve velocity and acceleration at time, then derives the tangent, normal, binormal and curvature for the animation key pair.
// @fnv 0x00a277c0
// pdb: NiPosKey::CoordinateFrame | NiPosKey.obj | retail, object-file run extension, low
// pdb params: fTime, pKey0, pKey1, eType, tangent, normal, binormal, curvature
// pdb locals: d1, fInvLength, d1Func, epsilon, cross, d2, fLengthSqr, fLength, d2Func
void __cdecl ComputeFrenetFrame(float time, const NiAnimationKey* key0, const NiAnimationKey* key1,
                                NiAnimationKey::KeyType type, NiPoint3& tangent, NiPoint3& normal, NiPoint3& binormal,
                                float& curvature)
{
    NiPosInterpFunction pFirstDerivative = DAT_011f3c18[type];
    NiPosInterpFunction pSecondDerivative = DAT_011f3b88[type];
    NiPoint3 velocity, vAcceleration;
    pFirstDerivative(time, key0, key1, &velocity);
    pSecondDerivative(time, key0, key1, &vAcceleration);
    float lengthSquared = velocity.Dot(velocity);
    float invLength = 1.0f / (float)sqrt(lengthSquared);
    reinterpret_cast<PointStorage&>(tangent) = ScaleCurveVector(velocity, invLength);
    PointStorage vCross = InitialCrossCurveVectors(velocity, vAcceleration);

    float crossLength = (float)sqrt(vCross.x * vCross.x + vCross.y * vCross.y + vCross.z * vCross.z);
    curvature = crossLength * invLength * invLength;
    if ((float)fabs(curvature) > 1e-6f)
    {
        float dot = velocity.Dot(vAcceleration);
        velocity *= dot;
        PointStorage vScaled = ScaleCurveVector(vAcceleration, lengthSquared);
        vAcceleration.x = vScaled.x - velocity.x;
        vAcceleration.y = vScaled.y - velocity.y;
        vAcceleration.z = vScaled.z - velocity.z;
        normal = vAcceleration;
    }
    else
    {
        curvature = 0.0f;
        if ((float)fabs(tangent.x) > 1e-6f || (float)fabs(tangent.y) > 1e-6f)
        {
            normal.x = tangent.y;
            normal.y = -tangent.x;
            normal.z = 0.0f;
        }
        else
        {
            normal.z = tangent.y;
            normal.y = -tangent.z;
            normal.x = 0.0f;
        }
    }
    normal.Unitize_004a0c10();
    reinterpret_cast<PointStorage&>(binormal) = CrossCurveVectors(tangent, normal);
}
