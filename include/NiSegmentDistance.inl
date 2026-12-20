// Segment queries shared by the collision code and the standalone Gamebryo build.
#include <cmath>

namespace {
float SegmentDot(const NiPoint3& a, const NiPoint3& b)
{
    return static_cast<float>(double(a.y) * b.y + double(a.x) * b.x + double(a.z) * b.z);
}

NiPoint3 SegmentDifference(const NiPoint3& a, const NiPoint3& b)
{
    NiPoint3 result;
    result.x = a.x - b.x;
    result.y = a.y - b.y;
    result.z = a.z - b.z;
    return result;
}

NiPoint3 SegmentCross(const NiPoint3& a, const NiPoint3& b)
{
    NiPoint3 v;
    v.x = static_cast<float>(double(a.y) * b.z - double(a.z) * b.y);
    v.y = static_cast<float>(double(a.z) * b.x - double(a.x) * b.z);
    v.z = static_cast<float>(double(a.x) * b.y - double(a.y) * b.x);
    return v;
}
}

// @fnv 0x00eaf1f0
float __cdecl DistanceSquaredToSegment(const NiPoint3& point, const NiSegment& segment, float& parameter)
{
    auto diff = SegmentDifference(point, segment.m_kOrigin);
    const auto& direction = segment.m_kDirection;
    parameter = SegmentDot(direction, diff);
    if (parameter <= 0.0f)
        parameter = 0.0f;
    else
    {
        const float lengthSquared = SegmentDot(direction, direction);
        if (parameter >= lengthSquared)
        {
            parameter = 1.0f;
            diff = SegmentDifference(diff, direction);
        }
        else
        {
            parameter /= lengthSquared;
            NiPoint3 offset = direction;
            offset *= parameter;
            diff = SegmentDifference(diff, offset);
        }
    }
    return SegmentDot(diff, diff);
}

// @fnv 0x00eaf310
// Keep the PC region tests and parameter order, even for parallel and
// zero-length segments. The x87 determinant rounds after subtraction.
float __cdecl NiSqrDistance_Compute(const NiSegment& a, const NiSegment& b, float& s, float& t)
{
    float edge;
    const auto vDelta = SegmentDifference(a.m_kOrigin, b.m_kOrigin);
    const float aa = SegmentDot(a.m_kDirection, a.m_kDirection);
    const float ab = -SegmentDot(b.m_kDirection, a.m_kDirection);
    const float bb = SegmentDot(b.m_kDirection, b.m_kDirection);
    const float ad = SegmentDot(a.m_kDirection, vDelta);
    const float bd = -SegmentDot(b.m_kDirection, vDelta);
    const float dd = SegmentDot(vDelta, vDelta);
    const float det = std::fabs(static_cast<float>(double(aa) * bb - double(ab) * ab));
    const auto vCross = SegmentCross(a.m_kDirection, b.m_kDirection);
    if (SegmentDot(vCross, vCross) > 0.000001f)
    {
        s = static_cast<float>(double(ab) * bd - double(bb) * ad);
        t = static_cast<float>(double(ab) * ad - double(aa) * bd);
        if (s >= 0.0f)
        {
            if (s <= det)
            {
                if (t >= 0.0f)
                {
                    if (t <= det)
                    {
                        float inv = 1.0f / det;
                        s *= inv;
                        t *= inv;
                        return std::fabs(static_cast<float>(s * (aa * s + ab * t + 2.0 * ad) + t * (ab * s + bb * t + 2.0 * bd) + dd));
                    }
                    t = 1.0f;
                    edge = ab + ad;
                    if (edge >= 0.0f)
                    {
                        s = 0.0f;
                        return std::fabs(static_cast<float>(bb + 2.0 * bd + dd));
                    }
                    if (-edge >= aa)
                    {
                        s = 1.0f;
                        return std::fabs(static_cast<float>(aa + bb + dd + 2.0 * (bd + edge)));
                    }
                    s = -edge / aa;
                    return std::fabs(static_cast<float>(edge * s + bb + 2.0 * bd + dd));
                }
                t = 0.0f;
                if (ad >= 0.0f)
                {
                    s = 0.0f;
                    return std::fabs(static_cast<float>(dd));
                }
                if (-ad >= aa)
                {
                    s = 1.0f;
                    return std::fabs(static_cast<float>(aa + 2.0 * ad + dd));
                }
                s = -ad / aa;
                return std::fabs(static_cast<float>(ad * s + dd));
            }
            if (t >= 0.0f)
            {
                if (t <= det)
                {
                    s = 1.0f;
                    edge = ab + bd;
                    if (edge >= 0.0f)
                    {
                        t = 0.0f;
                        return std::fabs(static_cast<float>(aa + 2.0 * ad + dd));
                    }
                    if (-edge >= bb)
                    {
                        t = 1.0f;
                        return std::fabs(static_cast<float>(aa + bb + dd + 2.0 * (ad + edge)));
                    }
                    t = -edge / bb;
                    return std::fabs(static_cast<float>(edge * t + aa + 2.0 * ad + dd));
                }
                edge = ab + ad;
                if (-edge <= aa)
                {
                    t = 1.0f;
                    if (edge >= 0.0f)
                    {
                        s = 0.0f;
                        return std::fabs(static_cast<float>(bb + 2.0 * bd + dd));
                    }
                    s = -edge / aa;
                    return std::fabs(static_cast<float>(edge * s + bb + 2.0 * bd + dd));
                }
                s = 1.0f;
                edge = ab + bd;
                if (-edge >= bb)
                {
                    t = 1.0f;
                    return std::fabs(static_cast<float>(aa + bb + dd + 2.0 * (ad + edge)));
                }
                if (edge > 0.0f)
                {
                    t = 0.0f;
                    return std::fabs(static_cast<float>(aa + 2.0 * ad + dd));
                }
                t = -edge / bb;
                return std::fabs(static_cast<float>(edge * t + aa + 2.0 * ad + dd));
            }
            if (-ad < aa)
            {
                t = 0.0f;
                if (ad >= 0.0f)
                {
                    s = 0.0f;
                    return std::fabs(static_cast<float>(dd));
                }
                s = -ad / aa;
                return std::fabs(static_cast<float>(ad * s + dd));
            }
            s = 1.0f;
            edge = ab + bd;
            if (edge >= 0.0f)
            {
                t = 0.0f;
                return std::fabs(static_cast<float>(aa + 2.0 * ad + dd));
            }
            if (-edge >= bb)
            {
                t = 1.0f;
                return std::fabs(static_cast<float>(aa + bb + dd + 2.0 * (ad + edge)));
            }
            t = -edge / bb;
            return std::fabs(static_cast<float>(edge * t + aa + 2.0 * ad + dd));
        }
        if (t >= 0.0f)
        {
            if (t <= det)
            {
                s = 0.0f;
                if (bd >= 0.0f)
                {
                    t = 0.0f;
                    return std::fabs(static_cast<float>(dd));
                }
                if (-bd >= bb)
                {
                    t = 1.0f;
                    return std::fabs(static_cast<float>(bb + 2.0 * bd + dd));
                }
                t = -bd / bb;
                return std::fabs(static_cast<float>(bd * t + dd));
            }
            edge = ab + ad;
            if (edge < 0.0f)
            {
                t = 1.0f;
                if (-edge >= aa)
                {
                    s = 1.0f;
                    return std::fabs(static_cast<float>(aa + bb + dd + 2.0 * (bd + edge)));
                }
                s = -edge / aa;
                return std::fabs(static_cast<float>(edge * s + bb + 2.0 * bd + dd));
            }
            s = 0.0f;
            edge = bb + bd;
            if (edge <= 0.0f)
            {
                t = 1.0f;
                return std::fabs(static_cast<float>(bb + 2.0 * bd + dd));
            }
            if (bd >= 0.0f)
            {
                t = 0.0f;
                return std::fabs(static_cast<float>(dd));
            }
            t = -bd / bb;
            return std::fabs(static_cast<float>(bd * t + dd));
        }
        if (ad < 0.0f)
        {
            t = 0.0f;
            if (-ad >= aa)
            {
                s = 1.0f;
                return std::fabs(static_cast<float>(aa + 2.0 * ad + dd));
            }
            s = -ad / aa;
            return std::fabs(static_cast<float>(ad * s + dd));
        }
        s = 0.0f;
        if (bd >= 0.0f)
        {
            t = 0.0f;
            return std::fabs(static_cast<float>(dd));
        }
        if (-bd >= bb)
        {
            t = 1.0f;
            return std::fabs(static_cast<float>(bb + 2.0 * bd + dd));
        }
        t = -bd / bb;
        return std::fabs(static_cast<float>(bd * t + dd));
    }
    if (ab > 0.0f)
    {
        if (ad >= 0.0f)
        {
            s = 0.0f;
            t = 0.0f;
            return std::fabs(static_cast<float>(dd));
        }
        if (-ad <= aa)
        {
            s = -ad / aa;
            t = 0.0f;
            return std::fabs(static_cast<float>(ad * s + dd));
        }
        s = 1.0f;
        edge = aa + ad;
        if (-edge >= ab)
        {
            t = 1.0f;
            return std::fabs(static_cast<float>(aa + bb + dd + 2.0 * (ab + ad + bd)));
        }
        t = -edge / ab;
        return std::fabs(static_cast<float>(aa + 2.0 * ad + dd + t * (bb * t + 2.0 * (ab + bd))));
    }
    if (-ad >= aa)
    {
        s = 1.0f;
        t = 0.0f;
        return std::fabs(static_cast<float>(aa + 2.0 * ad + dd));
    }
    if (ad <= 0.0f)
    {
        s = -ad / aa;
        t = 0.0f;
        return std::fabs(static_cast<float>(ad * s + dd));
    }
    s = 0.0f;
    if (ad >= -ab)
    {
        t = 1.0f;
        return std::fabs(static_cast<float>(bb + 2.0 * bd + dd));
    }
    t = -ad / ab;
    return std::fabs(static_cast<float>(dd + t * (2.0 * bd + bb * t)));
}
