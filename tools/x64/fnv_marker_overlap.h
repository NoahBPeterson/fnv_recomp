#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

// Grid selection from 005878d0 and projected marker edges from 00439940.
// Positions, unlike cell keys, are not narrowed to short before range checks.
namespace FnvCellScene {

// PC 00c382b0 / 00c365f0 use an axis-by-axis test for a sphere, not a
// distance-to-corners test. Return 0 outside, 1 intersecting, 2 contained.
struct Box
{
    float center[3], extent[3];
    const float (*axis)[3];

    template<class Vector>
    Box(const Vector& c, const Vector& e, const float (*rotation)[3] = nullptr)
        : center{c.x,c.y,c.z}, extent{e.x,e.y,e.z}, axis(rotation) {}

    float Axis(unsigned row, unsigned col) const
    {
        return axis ? axis[row][col] : row == col ? 1.0f : 0.0f;
    }

    float Radius() const
    {
        return std::sqrt(extent[0]*extent[0] + extent[1]*extent[1] + extent[2]*extent[2]);
    }

    template<class Vector>
    int Classify(const Vector& p, float radius, float tolerance = 0) const
    {
        bool inside = true;
        for (unsigned i = 0; i < 3; ++i)
        {
            const float d = std::fabs((p.x-center[0])*Axis(0,i) +
                (p.y-center[1])*Axis(1,i) + (p.z-center[2])*Axis(2,i));
            if (d - (extent[i] + radius) > tolerance)
                return 0;
            if (d - (extent[i] - radius) > tolerance)
                inside = false;
        }
        return inside ? 2 : 1;
    }

    template<class Vector>
    void Vertex(unsigned i, Vector& out) const
    {
        const float x = (i & 4) ? -extent[0] : extent[0];
        const float y = (i & 2) ? -extent[1] : extent[1];
        const float z = (i & 1) ? -extent[2] : extent[2];
        out.x = center[0] + Axis(0,0)*x + Axis(0,1)*y + Axis(0,2)*z;
        out.y = center[1] + Axis(1,0)*x + Axis(1,1)*y + Axis(1,2)*z;
        out.z = center[2] + Axis(2,0)*x + Axis(2,1)*y + Axis(2,2)*z;
    }

    bool Contains(const Box& other) const
    {
        struct Point { float x, y, z; } p;
        for (unsigned i = 0; i < 8; ++i)
        {
            other.Vertex(i, p);
            if (!Classify(p, 0))
                return false;
        }
        return true;
    }

    // Equivalent to checking the eight corners against each active plane:
    // the projected radius gives the furthest corner along its normal.
    template<class Planes>
    bool Visible(const Planes& planes) const
    {
        for (unsigned i = 0; i < 6; ++i)
        {
            if (!(planes.m_uiActivePlaneMask & (1u << i)))
                continue;
            const auto& plane = planes.m_akPlanes[i];
            const auto& n = plane.m_kNormal;
            float d = n.x*center[0] + n.y*center[1] + n.z*center[2] - plane.m_fConstant;
            for (unsigned j = 0; j < 3; ++j)
                d += std::fabs(n.x*Axis(0,j) + n.y*Axis(1,j) + n.z*Axis(2,j)) * extent[j];
            if (d < 0)
                return false;
        }
        return true;
    }
};

struct Projection
{
    struct Point { float x, y, z; };
    Point corner[8];

    template<class Vector>
    Projection(const Vector& center, const Vector& half, const float (&axis)[3][3])
    {
        const Box box(center, half, axis);
        for (unsigned i = 0; i < 8; ++i)
            box.Vertex(i, corner[i]);
    }

    template<class Crosses>
    bool Intersects(int x, int y, Crosses crosses) const
    {
        // The four even-parity vertices each provide three edges.
        for (unsigned i : {0u, 3u, 5u, 6u})
            for (unsigned bit : {1u, 2u, 4u})
                if (crosses(x, y, corner[i], corner[i ^ bit]))
                    return true;
        return false;
    }
};

template<class Ref>
struct Overlaps
{
    using List = std::vector<Ref*>;
    std::unordered_map<std::uint32_t, List> cells;

    static std::uint32_t Key(int x, int y)
    {
        return (static_cast<std::uint32_t>(x) << 16) | static_cast<std::uint16_t>(y);
    }

    static bool Grid(float position, int& result)
    {
        // Truncate first, then arithmetic shift. In particular -0.5 maps to 0.
        if (!(position >= -134217728.0f && position < 134217728.0f))
            return false;
        result = static_cast<int>(position) >> 12;
        return true;
    }

    template<class Vector, class Crosses>
    void Add(Ref* ref, const Vector& p, const Vector& e, const float (&axis)[3][3], Crosses crosses)
    {
        const float r = std::sqrt(e.x*e.x + e.y*e.y + e.z*e.z);
        int cx, cy, xmin, ymin, xmax, ymax;
        if (!ref || !Grid(p.x, cx) || !Grid(p.y, cy) ||
            !Grid(p.x - r, xmin) || !Grid(p.y - r, ymin) ||
            !Grid(p.x + r, xmax) || !Grid(p.y + r, ymax))
            return;
        const Projection box(p, e, axis);
        for (int x = xmin; x <= xmax; ++x)
            for (int y = ymin; y <= ymax; ++y)
            {
                if ((x == cx && y == cy) || !box.Intersects(x, y, crosses))
                    continue;
                auto& list = cells[Key(x, y)];
                if (std::find(list.begin(), list.end(), ref) == list.end())
                    list.push_back(ref);
            }
    }

    const List* Find(int x, int y) const
    {
        auto pos = cells.find(Key(x, y));
        return pos == cells.end() ? nullptr : &pos->second;
    }
};
} // namespace FnvCellScene
