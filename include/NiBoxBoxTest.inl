#include "NiBoxBV.h"
#include "NiBoxPair.h"
#include "NiVolumeQueries.h"

// @fnv 0x00ea0ad0
bool __cdecl NiBoxBV_BoxBoxTestIntersect(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1)
{
    const auto& a = static_cast<const NiBoxBV&>(first).m_kBox;
    const auto& b = static_cast<const NiBoxBV&>(second).m_kBox;
    const auto* ea = a.m_afExtent;
    const auto* eb = b.m_afExtent;
    NiCollision::BoxPair pair;
    if (!pair.VisitAxes(time, a, v0, b, v1, [](unsigned, float start, double end, float radius) {
        return !((start > radius && end > radius) || (start < -radius && end < -radius));
    }))
        return false;

    const auto& c = pair.c;
    const auto& velocity = pair.velocity;
    // The remaining six axes are perpendicular to the relative motion.
    // Here the PC rounds each determinant before taking its magnitude.
    const NiPoint3 cross = velocity.Cross(pair.d0);
    for (unsigned side = 0; side < 2; ++side)
    {
        const auto& box = side ? b : a;
        const auto* extent = box.m_afExtent;
        const auto* other = side ? ea : eb;
        float speeds[3];
        for (unsigned i = 0; i < 3; ++i)
            speeds[i] = velocity.DotProduct(box.m_akAxis[i]);
        for (unsigned i = 0; i < 3; ++i)
        {
            const unsigned p = (i + 1) % 3, q = (i + 2) % 3;
            const float radius = static_cast<float>(double(extent[p]) * std::fabs(speeds[q]) +
                                                    double(extent[q]) * std::fabs(speeds[p]));
            float projection[3];
            for (unsigned j = 0; j < 3; ++j)
            {
                const float x = side ? c[j][p] : c[p][j];
                const float y = side ? c[j][q] : c[q][j];
                projection[j] = static_cast<float>(double(x) * speeds[q] - double(y) * speeds[p]);
            }
            if (std::fabs(box.m_akAxis[i].DotProduct(cross)) > radius + NiCollision::ProjectedExtent(other, projection))
                return false;
        }
    }
    return true;
}
