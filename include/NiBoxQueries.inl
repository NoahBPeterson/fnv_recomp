#include "NiBoxQueries.h"

namespace NiBoxQueries
{
    // Keep the PC float stores after the projection and each accumulated square.
    static float Project(const NiPoint3& axis, const NiPoint3& v)
    {
        return float(double(axis.x) * v.x + double(axis.y) * v.y + double(axis.z) * v.z);
    }

    static void ToLocal(const NiPoint3& point, const NiBox& box, float p[3])
    {
        NiPoint3 diff;
        diff.x = point.x - box.m_kCenter.x;
        diff.y = point.y - box.m_kCenter.y;
        diff.z = point.z - box.m_kCenter.z;
        for (int i = 0; i < 3; ++i)
            p[i] = Project(box.m_akAxis[i], diff);
    }

    static void ClampAxis(float& value, float extent, float& distance)
    {
        float delta;
        if (value < -extent)
        {
            delta = value + extent;
            value = -extent;
        }
        else if (value > extent)
        {
            delta = value - extent;
            value = extent;
        }
        else
            return;
        distance = float(distance + double(delta) * delta);
    }

    // @fnv 0x00eb4490
    void ClampPointToBox(const NiBox& box, float p[3], float& distance)
    {
        for (int i = 0; i < 3; ++i)
            ClampAxis(p[i], box.m_afExtent[i], distance);
    }

    // @fnv 0x00eb4590
    // NiDistSegBox.obj: Face. The line has been reflected into the positive octant.
    // Test the +i face first, then its edges and finally the shared corner.
    void Face(const NiBox& box, int i, int j, int k, float p[3], const float d[3], const float minus[3],
              float& t, float& distance)
    {
        const float* extent = box.m_afExtent;
        const float plusJ = p[j] + extent[j];
        const float plusK = p[k] + extent[k];
        const bool insideJ = double(d[i]) * plusJ >= double(d[j]) * minus[i];
        const bool insideK = double(d[i]) * plusK >= double(d[k]) * minus[i];
        p[i] = extent[i];
        if (insideJ && insideK)
        {
            const float inv = 1.0f / d[i];
            p[j] = float(p[j] - double(d[j]) * minus[i] * inv);
            p[k] = float(p[k] - double(d[k]) * minus[i] * inv);
            t = -minus[i] * inv;
            return;
        }

        // Measure the candidate along each edge starting at its negative end.
        // When both projections miss the face, the j edge wins a tie.
        float offsetJ = plusJ;
        float offsetK = plusK;
        p[j] = -extent[j];
        p[k] = -extent[k];
        float lengthSquared = 0.0f;
        float edgeOffset = 0.0f;
        bool onJ = false;
        if (!insideK)
        {
            lengthSquared = float(double(d[i]) * d[i] + double(d[k]) * d[k]);
            edgeOffset = float(double(lengthSquared) * plusJ -
                               d[j] * (double(d[i]) * minus[i] + double(d[k]) * plusK));
            onJ = insideJ || edgeOffset >= 0.0f;
        }
        if (onJ)
        {
            if (edgeOffset <= 2.0 * lengthSquared * extent[j])
            {
                const float along = edgeOffset / lengthSquared;
                offsetJ = plusJ - along;
                p[j] = along - extent[j];
            }
            else
            {
                offsetJ = minus[j];
                p[j] = extent[j];
            }
            lengthSquared = float(lengthSquared + double(d[j]) * d[j]);
        }
        else
        {
            lengthSquared = float(double(d[i]) * d[i] + double(d[j]) * d[j]);
            edgeOffset = float(double(lengthSquared) * plusK -
                               d[k] * (double(d[i]) * minus[i] + double(d[j]) * plusJ));
            if (insideK || edgeOffset >= 0.0f)
            {
                if (edgeOffset <= 2.0 * lengthSquared * extent[k])
                {
                    const float along = edgeOffset / lengthSquared;
                    offsetK = plusK - along;
                    p[k] = along - extent[k];
                }
                else
                {
                    offsetK = minus[k];
                    p[k] = extent[k];
                }
            }
            lengthSquared = float(lengthSquared + double(d[k]) * d[k]);
        }
        const float delta = float(double(d[i]) * minus[i] + double(d[j]) * offsetJ + double(d[k]) * offsetK);
        t = -delta / lengthSquared;
        distance = float(double(minus[i]) * minus[i] + double(offsetJ) * offsetJ +
                         double(offsetK) * offsetK + double(delta) * t + distance);
    }

    // @fnv 0x00eb4cd0
    void CaseNoZeros(const NiBox& box, float p[3], const float d[3], float& t, float& distance)
    {
        const float minus[] = {p[0] - box.m_afExtent[0], p[1] - box.m_afExtent[1], p[2] - box.m_afExtent[2]};
        // EB4CD0 rounds both products to float before choosing the face.
        const float dxPy = d[0] * minus[1], dyPx = d[1] * minus[0];
        if (dyPx >= dxPy)
        {
            const float dzPx = d[2] * minus[0], dxPz = d[0] * minus[2];
            if (dzPx >= dxPz)
                return Face(box, 0, 1, 2, p, d, minus, t, distance);
        }
        else
        {
            const float dzPy = d[2] * minus[1], dyPz = d[1] * minus[2];
            if (dzPy >= dyPz)
                return Face(box, 1, 2, 0, p, d, minus, t, distance);
        }
        Face(box, 2, 0, 1, p, d, minus, t, distance);
    }

    // @fnv 0x00eb4de0
    void Case0(const NiBox& box, int i, int j, int k, float p[3], const float d[3], float& t, float& distance)
    {
        const float* extent = box.m_afExtent;
        const float minusI = p[i] - extent[i], minusJ = p[j] - extent[j];
        const float productI = d[j] * minusI, productJ = d[i] * minusJ;
        const bool useI = productI >= productJ;
        const int face = useI ? i : j;
        const int other = useI ? j : i;
        const float minus = useI ? minusI : minusJ;
        const float product = useI ? productI : productJ;
        p[face] = extent[face];
        const float plus = p[other] + extent[other];
        const float delta = float(product - double(d[face]) * plus);
        if (delta >= 0.0f)
        {
            const float inv = float(1.0 / (double(d[i]) * d[i] + double(d[j]) * d[j]));
            distance = float(distance + double(delta) * delta * inv);
            p[other] = -extent[other];
            t = float(-(double(d[face]) * minus + double(d[other]) * plus) * inv);
        }
        else
        {
            const float inv = 1.0f / d[face];
            p[other] = float(p[other] - double(product) * inv);
            t = -minus * inv;
        }
        ClampAxis(p[k], extent[k], distance);
    }

    // @fnv 0x00eb5010
    void Case00(const NiBox& box, int i, int j, int k, float p[3], const float d[3], float& t, float& distance)
    {
        const float* extent = box.m_afExtent;
        t = float((double(extent[i]) - p[i]) / d[i]);
        p[i] = extent[i];
        ClampAxis(p[j], extent[j], distance);
        ClampAxis(p[k], extent[k], distance);
    }
}

// @fnv 0x00eb42e0
float __cdecl PointBoxDistance(const NiPoint3& point, const NiBox& box, float& x, float& y, float& z)
{
    float p[3];
    NiBoxQueries::ToLocal(point, box, p);
    float distance = 0.0f;
    NiBoxQueries::ClampPointToBox(box, p, distance);
    x = p[0];
    y = p[1];
    z = p[2];
    return distance;
}

// @fnv 0x00eb50f0
float __cdecl SegmentBoxDistance(const NiSegment& segment, const NiBox& box, float& t, float& x, float& y, float& z)
{
    float p[3], d[3];
    NiBoxQueries::ToLocal(segment.m_kOrigin, box, p);
    bool reflected[3];
    for (int i = 0; i < 3; ++i)
    {
        d[i] = NiBoxQueries::Project(box.m_akAxis[i], segment.m_kDirection);
        reflected[i] = d[i] < 0.0f;
        if (reflected[i])
        {
            p[i] = -p[i];
            d[i] = -d[i];
        }
    }

    // Find the closest point on the infinite line. For an interval of
    // intersections the PC selects its exit, not its entry or midpoint.
    float distance = 0.0f;
    t = 0.0f;
    const unsigned axes = (d[0] > 0.0f ? 1u : 0u) | (d[1] > 0.0f ? 2u : 0u) | (d[2] > 0.0f ? 4u : 0u);
    switch (axes)
    {
    case 7: NiBoxQueries::CaseNoZeros(box, p, d, t, distance); break;
    case 3: NiBoxQueries::Case0(box, 0, 1, 2, p, d, t, distance); break;
    case 5: NiBoxQueries::Case0(box, 0, 2, 1, p, d, t, distance); break;
    case 6: NiBoxQueries::Case0(box, 1, 2, 0, p, d, t, distance); break;
    case 1: NiBoxQueries::Case00(box, 0, 1, 2, p, d, t, distance); break;
    case 2: NiBoxQueries::Case00(box, 1, 0, 2, p, d, t, distance); break;
    case 4: NiBoxQueries::Case00(box, 2, 0, 1, p, d, t, distance); break;
    case 0: NiBoxQueries::ClampPointToBox(box, p, distance); break;
    }

    // Only use the line result for a parameter in [0,1]. Reproject the
    // actual endpoint otherwise, not the reflected box-space line point.
    if (!(t >= 0.0f))
    {
        t = 0.0f;
        return PointBoxDistance(segment.m_kOrigin, box, x, y, z);
    }
    if (t > 1.0f)
    {
        t = 1.0f;
        NiPoint3 end;
        end.x = segment.m_kOrigin.x + segment.m_kDirection.x;
        end.y = segment.m_kOrigin.y + segment.m_kDirection.y;
        end.z = segment.m_kOrigin.z + segment.m_kDirection.z;
        return PointBoxDistance(end, box, x, y, z);
    }
    x = reflected[0] ? -p[0] : p[0];
    y = reflected[1] ? -p[1] : p[1];
    z = reflected[2] ? -p[2] : p[2];
    return distance;
}
