#include "NiOBBox.h"
#include <cfloat>
#include <cmath>

namespace
{
NiPoint3 Difference(NiPoint3 lhs, const NiPoint3& rhs)
{
    lhs.x -= rhs.x;
    lhs.y -= rhs.y;
    lhs.z -= rhs.z;
    return lhs;
}
}

// @fnv 0x00eba480
void NiOBBox::Transform(const NiTransform& transform)
{
    world.m_kCenter = transform.m_Rotate * local.m_kCenter;
    world.m_kCenter *= transform.m_fScale;
    world.m_kCenter += transform.m_Translate;
    for (unsigned i = 0; i < 3; ++i)
    {
        world.m_akAxis[i] = transform.m_Rotate * local.m_akAxis[i];
        world.m_afExtent[i] = local.m_afExtent[i] * transform.m_fScale;
    }
}

// @fnv 0x00ebf4a0
void NiOBBox::ComputeNormal(const NiPoint3& point, NiPoint3& normal) const
{
    NiPoint3 ratios;
    for (unsigned i = 0; i < 3; ++i)
        ratios.components[i] = world.m_afExtent[i];
    ratios.Unitize_004a0c10();
    for (unsigned i = 0; i < 3; ++i)
    {
        if (ratios.components[i] <= 0.0001f)
        {
            normal = world.m_akAxis[i];
            return;
        }
    }
    const NiPoint3 delta = Difference(point, world.m_kCenter);
    for (unsigned i = 0; i < 3; ++i)
    {
        const float extent = world.m_afExtent[i];
        normal.components[i] = static_cast<float>(delta.DotProduct(world.m_akAxis[i]) / (double(extent) * extent));
    }
    normal.Unitize_004a0c10();
}

// @fnv 0x00ebf610
int NiOBBox::TestIntersection(const NiPoint3& origin, const NiPoint3& direction) const
{
    const NiPoint3 delta = Difference(world.m_kCenter, origin);
    float nearTime = -FLT_MAX, farTime = FLT_MAX;
    for (unsigned i = 0; i < 3; ++i)
    {
        const auto& axis = world.m_akAxis[i];
        const float extent = std::fabs(world.m_afExtent[i]);
        const float p = delta.DotProduct(axis);
        const float q = direction.DotProduct(axis);
        if (std::fabs(q) > 1.e-7f)
        {
            const float inverse = 1.0f / q;
            const float t0 = static_cast<float>((double(p) + extent) * inverse);
            const float t1 = static_cast<float>((double(p) - extent) * inverse);
            const float enter = t0 > t1 ? t1 : t0;
            const float leave = t0 > t1 ? t0 : t1;
            if (nearTime < enter)
                nearTime = enter;
            if (farTime > leave)
                farTime = leave;
            if (nearTime > farTime || farTime < 0)
                return 0;
        }
        else if (std::fabs(p) > extent)
            return 0;
    }
    return 1;
}

namespace
{
// Unlike the NiBoxBV sweep, tree boxes project velocity before adding
// the displacement. The PC stores the individual products before abs.
float Radius(const float* extents, const float* dots)
{
    return static_cast<float>(double(std::fabs(extents[0] * dots[0])) +
        std::fabs(extents[1] * dots[1]) + std::fabs(extents[2] * dots[2]));
}

struct TreeSweep
{
    const NiBox& a;
    const NiBox& b;
    const NiPoint3& v0;
    const NiPoint3& v1;
    float time;
    NiPoint3 delta, velocity;
    float c[3][3];
    float contact = 0;
    unsigned hit = 0;
    float side = 0;

    TreeSweep(const NiOBBox& first, const NiOBBox& second)
        : a(first.world), b(second.world), v0(first.root->GetSourceVelocity()),
          v1(second.root->GetSourceVelocity()), time(first.root->GetDeltaTime()),
          delta(Difference(b.m_kCenter, a.m_kCenter)), velocity(Difference(v1, v0))
    {}

    bool Accept(unsigned axis, float start, float end, float radius, bool find)
    {
        float sign;
        if (start > radius)
        {
            if (end > radius)
                return false;
            sign = 1;
        }
        else if (start < -radius)
        {
            if (end < -radius)
                return false;
            sign = -1;
        }
        else
            return true;

        if (find)
        {
            const float candidate = static_cast<float>(double(time) * (double(sign) * radius - start) /
                                                       (double(end) - start));
            if (candidate > contact)
            {
                hit = axis;
                side = sign;
                contact = candidate;
            }
        }
        return true;
    }

    bool CheckAxes(bool find)
    {
        const auto* ea = a.m_afExtent;
        const auto* eb = b.m_afExtent;
        float d0[3], d1[3];
        for (unsigned i = 0; i < 3; ++i)
        {
            const auto& axis = a.m_akAxis[i];
            for (unsigned j = 0; j < 3; ++j)
                c[i][j] = axis.DotProduct(b.m_akAxis[j]);
            d0[i] = axis.DotProduct(delta);
            d1[i] = static_cast<float>(d0[i] + double(time) * velocity.DotProduct(axis));
            // EBC62B and EBC7FC reuse A0's distances but not its radius.
            // All three projections are still needed by the edge tests.
            const unsigned k = find ? 0 : i;
            if (!Accept(i + 1, d0[k], d1[k], std::fabs(ea[i]) + Radius(eb, c[i]), find))
                return false;
        }
        for (unsigned j = 0; j < 3; ++j)
        {
            const auto& axis = b.m_akAxis[j];
            const float column[] = {c[0][j], c[1][j], c[2][j]};
            const float start = axis.DotProduct(delta);
            const float end = static_cast<float>(start + double(time) * velocity.DotProduct(axis));
            if (!Accept(j + 4, start, end, Radius(ea, column) + std::fabs(eb[j]), find))
                return false;
        }
        for (unsigned i = 0; i < 3; ++i)
        {
            const unsigned p = (i + 1) % 3, q = (i + 2) % 3;
            for (unsigned j = 0; j < 3; ++j)
            {
                const unsigned r = (j + 1) % 3, s = (j + 2) % 3;
                const float ra = std::fabs(ea[p] * c[q][j]) + std::fabs(ea[q] * c[p][j]);
                const float rb = std::fabs(eb[r] * c[i][s]) + std::fabs(eb[s] * c[i][r]);
                const float start = static_cast<float>(double(d0[q]) * c[p][j] - double(d0[p]) * c[q][j]);
                const float end = static_cast<float>(double(d1[q]) * c[p][j] - double(d1[p]) * c[q][j]);
                if (!Accept(i * 3 + j + 7, start, end, ra + rb, find))
                    return false;
            }
        }
        return true;
    }

    bool CheckMotion() const
    {
        const NiPoint3 cross = velocity.Cross(delta);
        for (unsigned k = 0; k < 2; ++k)
        {
            const auto& box = k ? b : a;
            const auto* other = k ? a.m_afExtent : b.m_afExtent;
            float speeds[3];
            for (unsigned i = 0; i < 3; ++i)
                speeds[i] = velocity.DotProduct(box.m_akAxis[i]);
            for (unsigned i = 0; i < 3; ++i)
            {
                const unsigned p = (i + 1) % 3, q = (i + 2) % 3;
                const float own = static_cast<float>(double(box.m_afExtent[p]) * std::fabs(speeds[q]) +
                                                     double(box.m_afExtent[q]) * std::fabs(speeds[p]));
                double sum = 0;
                for (unsigned j = 0; j < 3; ++j)
                {
                    const float x = k ? c[j][p] : c[p][j];
                    const float y = k ? c[j][q] : c[q][j];
                    const float det = static_cast<float>(double(x) * speeds[q] - double(y) * speeds[p]);
                    sum += double(other[j]) * std::fabs(det);
                }
                if (std::fabs(box.m_akAxis[i].DotProduct(cross)) > own + static_cast<float>(sum))
                    return false;
            }
        }
        return true;
    }

    // The tree uses sequentially rounded vector sums, without the final
    // position clamp performed by NiBoxBV.
    static NiPoint3 Corner(const NiBox& box, NiPoint3 motion, float t, const float* x)
    {
        motion *= t;
        motion += box.m_kCenter;
        for (unsigned i = 0; i < 3; ++i)
        {
            NiPoint3 offset = box.m_akAxis[i];
            offset *= x[i];
            motion += offset;
        }
        return motion;
    }

    static float SignedExtent(float projection, float extent)
    {
        return projection > 0 ? extent : projection < 0 ? -extent : 0.0f;
    }

    NiPoint3 ContactPoint() const
    {
        if (hit <= 6)
        {
            const bool faceA = hit <= 3;
            const unsigned axis = hit - (faceA ? 1 : 4);
            const auto& other = faceA ? b : a;
            float offset[3];
            for (unsigned k = 0; k < 3; ++k)
            {
                const float dot = faceA ? c[axis][k] : c[k][axis];
                offset[k] = SignedExtent(dot, (faceA ? -side : side) * other.m_afExtent[k]);
            }
            return Corner(other, faceA ? v1 : v0, contact, offset);
        }

        // Edge contact on A[i] x B[j]. Fix the two transverse coordinates
        // of each edge, then solve for the coordinate along the first.
        const unsigned i = (hit - 7) / 3, j = (hit - 7) % 3;
        const unsigned p = (i + 1) % 3, q = (i + 2) % 3;
        const unsigned r = (j + 1) % 3, s = (j + 2) % 3;
        float x[3], y[3];
        x[p] = SignedExtent(c[q][j], -side * a.m_afExtent[p]);
        x[q] = SignedExtent(c[p][j],  side * a.m_afExtent[q]);
        y[r] = SignedExtent(c[i][s], -side * b.m_afExtent[r]);
        y[s] = SignedExtent(c[i][r],  side * b.m_afExtent[s]);
        x[i] = 0;
        const float divisor = static_cast<float>(1.0 - double(c[i][j]) * c[i][j]);
        if (std::fabs(divisor) > 1.0e-6f)
        {
            NiPoint3 d = velocity;
            d *= contact;
            d += delta;
            // Accumulate in array order, including when the cyclic indices wrap.
            const unsigned lo = j == 0 ? 1 : 0, hi = j == 2 ? 1 : 2;
            const float tmp = static_cast<float>(double(c[p][j]) * x[p] + double(c[q][j]) * x[q]
                                                 - b.m_akAxis[j].DotProduct(d));
            x[i] = static_cast<float>((a.m_akAxis[i].DotProduct(d) + double(c[i][j]) * tmp +
                                       double(c[i][lo]) * y[lo] + double(c[i][hi]) * y[hi]) / divisor);
        }
        return Corner(a, v0, contact, x);
    }
};
}

// @fnv 0x00eba680
int NiOBBox::TestIntersection(const NiOBBox& other) const
{
    TreeSweep sweep(*this, other);
    return sweep.CheckAxes(false) && sweep.CheckMotion();
}

// @fnv 0x00ebc2a0
int NiOBBox::FindIntersection(const NiOBBox& other, float& time, NiPoint3& point) const
{
    TreeSweep sweep(*this, other);
    if (!sweep.CheckAxes(true))
        return 0;
    time = sweep.contact;
    if (sweep.hit)
        point = sweep.ContactPoint();
    return 1;
}
