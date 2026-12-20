#pragma once

#include "NiBox.h"
#include <cmath>

namespace NiCollision
{
    inline float ProjectedExtent(const float* extents, const float* projections)
    {
        return static_cast<float>(double(extents[1]) * std::fabs(projections[1]) +
                                  double(extents[0]) * std::fabs(projections[0]) +
                                  double(extents[2]) * std::fabs(projections[2]));
    }

// EA0AD0 and EA7D40 evaluate the same six face and nine edge axes in
// this order. Only the boolean test goes on to check the six motion axes.
struct BoxPair
{
    NiPoint3 velocity, d0;
    float c[3][3];

    template<class Visitor>
    bool VisitAxes(float time, const NiBox& a, const NiPoint3& v0, const NiBox& b,
                   const NiPoint3& v1, Visitor visit)
    {
        const auto* ea = a.m_afExtent;
        const auto* eb = b.m_afExtent;
        for (unsigned i = 0; i < 3; ++i)
        {
            velocity.components[i] = v1.components[i] - v0.components[i];
            d0.components[i] = b.m_kCenter.components[i] - a.m_kCenter.components[i];
        }
        NiPoint3 d1 = velocity;
        d1 *= time;
        d1 += d0;

        // Three face axes from each box. The time interval is closed.
        float ad0[3], ad1[3];
        for (unsigned i = 0; i < 3; ++i)
        {
            const auto& axis = a.m_akAxis[i];
            for (unsigned j = 0; j < 3; ++j)
                c[i][j] = axis.DotProduct(b.m_akAxis[j]);
            ad0[i] = axis.DotProduct(d0);
            ad1[i] = axis.DotProduct(d1);
            if (!visit(i + 1, ad0[i], ad1[i], ea[i] + ProjectedExtent(eb, c[i])))
                return false;
        }
        for (unsigned j = 0; j < 3; ++j)
        {
            const auto& axis = b.m_akAxis[j];
            const float column[] = {c[0][j], c[1][j], c[2][j]};
            if (!visit(j + 4, axis.DotProduct(d0), axis.DotProduct(d1), ProjectedExtent(ea, column) + eb[j]))
                return false;
        }

        // Both variants store the start determinant. Test compares the widened
        // end determinant; Find rounds it in its visitor before computing a time.
        for (unsigned i = 0; i < 3; ++i)
        {
            const unsigned p = (i + 1) % 3, q = (i + 2) % 3;
            for (unsigned j = 0; j < 3; ++j)
            {
                const unsigned r = (j + 1) % 3, s = (j + 2) % 3;
                const float start = static_cast<float>(double(ad0[q]) * c[p][j] - double(ad0[p]) * c[q][j]);
                const double end = double(ad1[q]) * c[p][j] - double(ad1[p]) * c[q][j];
                const float ra = static_cast<float>(double(ea[p]) * std::fabs(c[q][j]) +
                                                    double(ea[q]) * std::fabs(c[p][j]));
                const float rb = static_cast<float>(double(eb[r]) * std::fabs(c[i][s]) +
                                                    double(eb[s]) * std::fabs(c[i][r]));
                if (!visit(7 + i * 3 + j, start, end, ra + rb))
                    return false;
            }
        }
        return true;
    }
};
}
