#pragma once

#include <cmath>
#include <memory>
#include <new>
#include <type_traits>
#include "NiPointer.h"

namespace FnvCellPhysics {
// ExtraHavok is type 1. Interior cells own a world here, exterior cells use
// the shared world instead. Either kind of cell can own a collision mesh.
// The last field releases first: the mesh may still need its world on removal.
template<class World, class Mesh>
struct References
{
    explicit References(World* world) : m_pHavokWorld(world) {}
    NiPointer<World> m_pHavokWorld;
    NiPointer<Mesh> spCellMopp;
};

// PC 0041ba60. Clearing just the mesh leaves the world reference alone.
// The caller holds the list lock across lookup, allocation and insertion.
template<class Record, class Mesh, class Insert>
void SetMesh(Record* record, Mesh* mesh, Insert insert)
{
    if (record)
        record->spCellMopp = mesh;
    else if (mesh)
    {
        auto* extra = new Record(nullptr);
        extra->spCellMopp = mesh;
        insert(extra);
    }
}

template<class World, class List, class Exterior>
World* ResolveWorld(bool interior, List& list, Exterior exterior)
{
    return interior ? list.GetHavokWorld() : exterior();
}

// 00552dc0. Publish the interior world before post-creation callbacks
// look it up. The mesh lifetime is independent of world creation.
template<class List, class Create, class Finish, class Mesh>
void Initialize(bool interior, List& list, Create create, Finish finish, Mesh mesh)
{
    if (interior && !list.GetHavokWorld())
    {
        auto* world = create();
        list.SetHavokWorld(world);
        finish(world);
    }
    if (!list.GetCellMopp())
        list.SetCellMopp(mesh());
}

// 00c917a0 / 00c91840: removal leaves a hole for the dispatcher's
// cleanup pass. The two interface addresses need not be the same.
template<class Array>
void Detach(Array& array, const void* value)
{
    for (int i = 0; i < array.m_iElementCount; ++i)
        if (array.m_data[i] == value)
        {
            array.m_data[i] = nullptr;
            return;
        }
}

// 0062f900: multiple contact points on the same body enqueue just once.
template<class List, class Record>
void QueueWaterRemoval(List& pending, const Record& record)
{
    using Link = std::remove_pointer_t<decltype(pending.m_pkHead)>;
    static_assert(sizeof(Link) == 3 * sizeof(void*));
    for (auto* it = pending.m_pkHead; it; it = it->m_pkNext)
        if (it->m_element->body == record.body)
            return;
    auto copy = std::make_unique<Record>(record);
    auto* memory = pending.m_kItemCount.Allocate();
    if (!memory)
        throw std::bad_alloc();
    // 004700d0 calls 0049fa20 (AddNodeHead): newest contact first.
    auto* link = ::new (memory) Link{pending.m_pkHead, nullptr, copy.release()};
    if (pending.m_pkHead)
        pending.m_pkHead->m_pkPrev = link;
    else
        pending.m_pkTail = link;
    pending.m_pkHead = link;
    ++pending.m_kItemCount.m_uiCount;
}

// 0062e860 calls 00631370 with no filter, no bounds check and no
// cancellation. Notify the zone before unlinking, then release the
// pooled link separately from the heap-allocated removal record.
template<class List, class Remove>
void DrainWaterRemovals(List& pending, Remove remove)
{
    while (auto* link = pending.m_pkHead)
    {
        auto* record = link->m_element;
        remove(record);
        pending.m_pkHead = link->m_pkNext;
        if (pending.m_pkHead)
            pending.m_pkHead->m_pkPrev = nullptr;
        else
            pending.m_pkTail = nullptr;
        --pending.m_kItemCount.m_uiCount;
        pending.m_kItemCount.Deallocate(link);
        delete record;
    }
}

// 0054c030. All coordinates here are in game units, including the
// converted broad-phase size. Only XY have a separate absolute limit.
struct Bounds
{
    explicit Bounds(float limit) : spanLimit(limit) {}

    static bool Includes(unsigned type)
    {
        return type != 30 && (type < 42 || type > 45);
    }

    template<class Point>
    bool Add(const Point& p, bool restored = false)
    {
        const float values[] = {p.x, p.y, p.z};
        for (unsigned i = 0; i != 3; ++i)
        {
            const float v = values[i];
            if (!std::isfinite(v) || (i != 2 && (restored ? std::fabs(v) >= 30000.f : std::fabs(v) > 30000.f))
                || (populated && std::fabs(v - Mid(i)) > spanLimit))
                return false;
        }
        for (unsigned i = 0; i != 3; ++i)
        {
            if (!populated || values[i] < lo[i]) lo[i] = values[i];
            if (!populated || values[i] > hi[i]) hi[i] = values[i];
        }
        populated = true;
        return true;
    }

    float Mid(unsigned i) const { return lo[i] * .5f + hi[i] * .5f; }
    float Span(unsigned i) const { return hi[i] - lo[i]; }
    bool TooWide() const { return Span(0) > spanLimit || Span(1) > spanLimit || Span(2) > spanLimit; }

    const float spanLimit;
    bool populated = false;
    float lo[3]{}, hi[3]{};
};
}
