#include "NiBoxBV.h"
#include "NiBoxPair.h"
#include "NiSphereBV.h"
#include "NiVolumeQueries.h"

#include <cfloat>

namespace
{
void ClampToBox(const NiBox& box, const NiPoint3& velocity, float time, NiPoint3& point)
{
    NiPoint3 center = velocity;
    center *= time;
    center += box.m_kCenter;
    NiPoint3 delta;
    delta.x = point.x - center.x;
    delta.y = point.y - center.y;
    delta.z = point.z - center.z;
    point = center;
    for (unsigned i = 0; i < 3; ++i)
    {
        const auto& axis = box.m_akAxis[i];
        float projection = axis.DotProduct(delta);
        const float extent = box.m_afExtent[i];
        if (projection > double(0.99f) * extent)
            projection = extent;
        else if (projection < -double(0.99f) * extent)
            projection = -extent;
        NiPoint3 step = axis;
        step *= projection;
        point += step;
    }
}

NiPoint3 CornerAt(const NiBox& box, const NiPoint3& velocity, float time, const float* x)
{
    NiPoint3 point;
    for (unsigned i = 0; i < 3; ++i)
    {
        double value = double(time) * velocity.components[i] + box.m_kCenter.components[i];
        for (unsigned j = 0; j < 3; ++j)
            value += double(x[j]) * box.m_akAxis[j].components[i];
        point.components[i] = static_cast<float>(value);
    }
    return point;
}

float SignedExtent(float projection, float extent)
{
    return projection > 0 ? extent : projection < 0 ? -extent : 0.0f;
}
}

// @fnv 0x00ea7730
void __cdecl ClampPositionToBoxes(float time, NiBoxBV& first, const NiPoint3& v0,
    NiBoxBV& second, const NiPoint3& v1, const float& contactTime, NiPoint3& point)
{
    // Probe the original candidate both times over the full sweep, even
    // when the first projection changes the point used for the second.
    NiSphereBV query(1.0f, NiPoint3::ZERO);
    query.m_kSphere = {point.x, point.y, point.z, 0.01f};
    if (!IntersectsSphereAndBox(time, first, v0, query, NiPoint3::ZERO))
        ClampToBox(first.m_kBox, v0, contactTime, point);
    if (!IntersectsSphereAndBox(time, second, v1, query, NiPoint3::ZERO))
        ClampToBox(second.m_kBox, v1, contactTime, point);
}

// @fnv 0x00ea7d40
bool __cdecl NiBoxBV_BoxBoxFindIntersect(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1, float& contactTime, NiPoint3& point,
    bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    auto& box0 = static_cast<NiBoxBV&>(first);
    auto& box1 = static_cast<NiBoxBV&>(second);
    const auto& a = box0.m_kBox;
    const auto& b = box1.m_kBox;
    NiCollision::BoxPair pair;
    unsigned hit = 0;
    float side = 0;
    contactTime = 0;
    const auto visit = [&](unsigned axis, float start, double endProjection, float radius) {
        const float end = static_cast<float>(endProjection);
        if ((start > radius && end > radius) || (start < -radius && end < -radius))
            return false;
        if (start <= radius && start >= -radius)
            return true;

        const float sign = start > radius ? 1.0f : -1.0f;
        const float candidate = static_cast<float>(double(time) * (double(sign) * radius - start) /
                                                   (double(end) - start));
        // A subsequent separating axis can still reject the whole sweep.
        // The time written by an earlier axis remains visible on that miss.
        if (candidate > double(contactTime) + FLT_EPSILON)
        {
            hit = axis;
            contactTime = candidate;
            side = sign;
        }
        return true;
    };
    if (!pair.VisitAxes(time, a, v0, b, v1, visit))
        return false;

    const auto& c = pair.c;
    if (!hit)
    {
        point = a.m_kCenter;
        point += b.m_kCenter;
        point *= 0.5f;
        if (calcNormals)
        {
            normal0.x = point.x - a.m_kCenter.x;
            normal0.y = point.y - a.m_kCenter.y;
            normal0.z = point.z - a.m_kCenter.z;
        }
    }
    else if (hit <= 6)
    {
        // Face contact: select the corner of the opposite box. The order
        // of the two position clamps changes with the owning face.
        const bool faceA = hit <= 3;
        const unsigned axis = hit - (faceA ? 1 : 4);
        const auto& other = faceA ? b : a;
        float offset[3];
        for (unsigned k = 0; k < 3; ++k)
        {
            const float dot = faceA ? c[axis][k] : c[k][axis];
            offset[k] = SignedExtent(dot, (faceA ? -side : side) * other.m_afExtent[k]);
        }
        point = CornerAt(other, faceA ? v1 : v0, contactTime, offset);
        if (faceA)
            ClampPositionToBoxes(time, box1, v1, box0, v0, contactTime, point);
        else
            ClampPositionToBoxes(time, box0, v0, box1, v1, contactTime, point);
        if (calcNormals)
        {
            normal0 = (faceA ? a : b).m_akAxis[axis];
            normal0 *= side;
            normal1 = normal0;
            normal1 *= -1;
        }
        return true;
    }
    else
    {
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
            NiPoint3 d = pair.velocity;
            d *= contactTime;
            d += pair.d0;
            // Accumulate in array order, including when the cyclic indices wrap.
            const unsigned lo = j == 0 ? 1 : 0, hi = j == 2 ? 1 : 2;
            const float tmp = static_cast<float>(double(c[p][j]) * x[p] + double(c[q][j]) * x[q]
                                                 - b.m_akAxis[j].DotProduct(d));
            x[i] = static_cast<float>((a.m_akAxis[i].DotProduct(d) + double(c[i][j]) * tmp +
                                       double(c[i][lo]) * y[lo] + double(c[i][hi]) * y[hi]) / divisor);
        }
        point = CornerAt(a, v0, contactTime, x);
        ClampPositionToBoxes(time, box0, v0, box1, v1, contactTime, point);
        if (calcNormals)
        {
            normal0 = a.m_akAxis[i].Cross(b.m_akAxis[j]);
            normal0 *= side;
        }
    }
    if (calcNormals)
    {
        const float n2 = static_cast<const NiPoint3&>(normal0).DotProduct(normal0);
        if (std::fabs(n2 - 1.0f) > FLT_EPSILON)
        {
            if (n2 > FLT_EPSILON)
                normal0.Unitize_004a0c10();
            else
            {
                normal0 = NiPoint3::ZERO;
                normal0.x = 1;
            }
        }
        normal1 = normal0;
        normal1 *= -1;
    }
    return true;
}
