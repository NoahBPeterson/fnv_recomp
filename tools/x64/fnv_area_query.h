#pragma once
#include <cfloat>
#include <cmath>

// PC 0054da20 and 005885f0. Reference enumeration returns false when
// the visitor asks to stop. Advance before calling out: the visitor may
// remove the current entry. The owner holds its recursive reference lock.
namespace FnvArea {
template<class Point>
bool Within(const Point& position, const Point& center, float radius)
{
    const float x = position.x - center.x;
    const float y = position.y - center.y;
    const float z = position.z - center.z;
    return x * x + y * y + z * z < radius * radius;
}

template<class Node, class Point, class Visit>
bool References(Node* link, const Point& a, float ra, const Point& b, float rb, Visit visit)
{
    const bool same = ra == rb && a.x == b.x && a.y == b.y && a.z == b.z;
    while (link && link->m_item) {
        auto* ref = link->m_item;
        link = link->m_pkNext;
        if (ra != FLT_MAX && !Within(*ref->GetPos(), a, ra))
            continue;
        if (rb != FLT_MAX && !same && !Within(*ref->GetPos(), b, rb))
            continue;
        if (visit(ref))
            return false;
    }
    return true;
}

// 0054fb70: shortest distance from the point to the 4096-unit cell
// rectangle in XY. The actual reference test above includes Z.
template<class Point>
bool Overlaps(int x, int y, const Point& center, float radius)
{
    if (radius == FLT_MAX)
        return true;
    const float left = x * 4096.f;
    const float bottom = y * 4096.f;
    const float dx = center.x < left ? left - center.x :
                     center.x > left + 4096.f ? center.x - (left + 4096.f) : 0.f;
    const float dy = center.y < bottom ? bottom - center.y :
                     center.y > bottom + 4096.f ? center.y - (bottom + 4096.f) : 0.f;
    return std::sqrt(dx * dx + dy * dy) < radius;
}

template<class Point, class World, class Visit>
void Cells(World& world, const Point& a, float ra, const Point& b, float rb, Visit visit)
{
    if (!(a.x >= -2147483648.f && a.x < 2147483648.f &&
          a.y >= -2147483648.f && a.y < 2147483648.f))
        return;
    int x = static_cast<int>(a.x) >> 12;
    int y = static_cast<int>(a.y) >> 12;
    if (auto* cell = world.GetCellAtGridPosition(x, y))
        if (!visit(cell))
            return;
    // Walk successive square perimeters, starting at the southwest
    // corner. Terminate when no loaded cell overlaps both radii.
    for (int span = 2; ; span += 2) {
        --x;
        --y;
        bool found = false;
        constexpr int stepX[] = {1, 0, -1, 0};
        constexpr int stepY[] = {0, 1, 0, -1};
        for (int side = 0; side < 4; ++side) {
            for (int i = 0; i < span; ++i, x += stepX[side], y += stepY[side]) {
                auto* cell = world.GetCellAtGridPosition(x, y);
                if (!cell || !Overlaps(x, y, a, ra) || !Overlaps(x, y, b, rb))
                    continue;
                found = true;
                if (!visit(cell))
                    return;
            }
        }
        if (!found)
            break;
    }
    if (auto* persistent = world.GetInteriorCell())
        visit(persistent);
}
}
