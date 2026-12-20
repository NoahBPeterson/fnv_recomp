#ifndef FNV_CONSOLE_NIPOINT3_INL
#define FNV_CONSOLE_NIPOINT3_INL


#include "nipoint3_decls.h"

// @fnv 0x00457990
// The PC rounds the sum to float, takes the double CRT sqrt via
// 004579E0 -> 004019B0 -> 004019D0, then returns a float.
float NiPoint3::ComputeMagnitude() const
{
    const double dx = x, dy = y, dz = z;
    const float squaredLength = static_cast<float>(dx * dx + dy * dy + dz * dz);
    return static_cast<float>(std::sqrt(static_cast<double>(squaredLength)));
}

// @fnv 0x00457910
// pdb: NiPoint3::UnitizeGetLength | TES.obj | debug, call graph, medium
// pdb locals: v2, v1, v3
float NiPoint3::UnitizeGetLength()
{
    float fScaleMultiplier = static_cast<const NiPoint3*>(this)->ComputeMagnitude();
    if (fScaleMultiplier > FnvMath::wideZeroTolerance)
    {
        float fInvLength = 1.0f / fScaleMultiplier;
        x *= fInvLength;
        y *= fInvLength;
        z *= fInvLength;
    }
    else
    {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
        fScaleMultiplier = 0.0f;
    }
    return fScaleMultiplier;
}

#pragma optimize("gty", on)
// @fnv 0x00a69990
// pdb: NiPlane::NiPlane | NiPlane.obj | debug, call graph (shared callers), high
// pdb params: kNormal, kPoint
NiPlane::NiPlane(const NiPoint3& kNormal, const NiPoint3& kPoint)
{
    *reinterpret_cast<NiPoint3*>(&m_kNormal) = kNormal;
    m_fConstant = kNormal.x * kPoint.x + kNormal.y * kPoint.y + kNormal.z * kPoint.z;
}
#pragma optimize("", off)

#endif
