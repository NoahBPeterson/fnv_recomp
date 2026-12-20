#include "NiSphereBV.h"
#include "NiVolumeQueries.h"

// @fnv 0x00eab9d0
bool __cdecl CheckSweptSphereOverlap(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1)
{
    const auto& a = static_cast<const NiSphereBV&>(first).m_kSphere;
    const auto& b = static_cast<const NiSphereBV&>(second).m_kSphere;
    NiPoint3 v, d;
    v.x = v1.x - v0.x;
    v.y = v1.y - v0.y;
    v.z = v1.z - v0.z;
    d.x = b.m_kCenter - a.m_kCenter;
    d.y = b.y - a.y;
    d.z = b.z - a.z;
    const float speed2 = v.DotProduct(v);
    const float dist2 = d.DotProduct(d);
    const float radius = a.m_fRadius + b.m_fRadius;
    const float radius2 = radius * radius;
    if (speed2 > 0)
    {
        const float approach = d.DotProduct(v);
        if (approach <= 0)
        {
            // The four scalar inputs are stored as floats; the PC compares
            // the last expression directly, without storing the products.
            if (-double(time) * speed2 <= approach)
                return double(speed2) * dist2 - double(approach) * approach <= double(speed2) * radius2;
            return time * (double(time) * speed2 + 2.0 * approach) + dist2 <= radius2;
        }
    }
    return dist2 <= radius2;
}
