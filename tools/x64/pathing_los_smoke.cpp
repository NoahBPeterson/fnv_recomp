// No actual world, renderer or navmesh data is needed to exercise the LOS map.
#include <cassert>
#include <cstdio>
#include <intrin.h>
#include "PathingLOSMap.h"
#include "NavMeshCollection.h"
#include "PathingNavMeshes.h"
#include "NiPointer.h"
#include "NiUIntMap.inl"
#include "fnv_native_nirefobject.inl"

// CPU-only inputs for the neighbor search. The world and geometry queries
// are fixtures; the append, ownership, filtering and Find loops are real.
struct SearchCell
{
    bool FUN_00425fd0() const { return true; }
    int FUN_0054ddd0() const { return 0; }
};
struct SearchPoint { bool overlaps = false; };
static bool DoBoundsOverlap(const SearchPoint* minimum, const SearchPoint*, const SearchPoint*, const SearchPoint*)
{
    return minimum->overlaps;
}
class NavMeshInfo
{
public:
    struct Neighbors
    {
        NavMeshInfo** pBuffer = nullptr;
        unsigned iSize = 0;
    } AdjacentNavMeshes, PreferredAdjacentNavMeshes;
    NavMeshPtr* handle = nullptr;
    bool ResolveNavMesh(NavMeshPtr& result)
    {
        if (handle)
            result = *handle;
        return handle != nullptr;
    }
};

// Isolate the other NavMesh virtuals, retaining the PC's +1c intrusive base,
// +0c ID and +40 triangle count so the real smart-pointer code adjusts this.
struct FormFixture
{
    virtual ~FormFixture() = default;
    unsigned pad[2];
    unsigned iFormID;
    unsigned remaining[3];
};
class NavMesh : public FormFixture, public NiRefObject
{
public:
    unsigned pad24[5];
    struct { unsigned vptr, data, iSize; } Triangles;
    unsigned pad44[48];
    NavMeshInfo* pNavMeshInfo = nullptr;
    const NavMeshInfo* GetNavMeshInfo_0068efb0();
    SearchCell* cell = nullptr;
    bool overlaps = true;
    SearchCell* FUN_0059bb30() const { return cell; }
    bool GetBounds_006969e0(SearchPoint* minimum, SearchPoint*) const
    {
        minimum->overlaps = overlaps;
        return true;
    }
    NavMesh(unsigned id, unsigned size)
    {
        iFormID = id;
        Triangles.iSize = size;
        assert(reinterpret_cast<char*>(static_cast<NiRefObject*>(this)) - reinterpret_cast<char*>(this) == 0x1c);
        assert(offsetof(NavMesh, iFormID) == 0xc && offsetof(NavMesh, Triangles) == 0x38);
        assert(offsetof(NavMesh, pNavMeshInfo) == 0x104);
    }
};

class TESObjectCELL
{
public:
    NavMeshCollection* navMeshes = nullptr;
    NavMeshCollection* GetNavMeshArray();
    void SetNavMeshArray(NavMeshCollection* meshes);
};
struct TES
{
    TESObjectCELL* pInteriorCell;
    TESObjectCELL** pExteriorBuffer;
};
static TES* g_TES;
struct
{
    unsigned count;
    unsigned GetUInt() const { return count; }
} g_011c3c90;

#include "los_bodies.inl"

static bool Visit(BSSimpleArray<NavMeshPtr>* apRetNavMeshes, SearchCell* centralCell)
{
    using CellResult = NavMesh;
    SearchPoint boxMin, boxMax;
#include "los_visit.inl"
}

struct PathInfoRecorder
{
    const NavMeshInfo* values[8]{};
    unsigned count = 0;
    void Add(const NavMeshInfo* entry)
    {
        assert(count < 8);
        values[count++] = entry;
    }
};

static void Merge(int pass, BSSimpleArray<NavMeshPtr>& DetailedPathMeshList,
                  PathInfoRecorder& DetailedPathInfoList)
{
#include "los_merge.inl"
}

static void CheckFindAndVisit()
{
    SearchCell interior, elsewhere;
    NavMeshPtr handles[9];
    NavMeshInfo records[9];
    for (unsigned i = 0; i < 9; ++i)
    {
        // Deliberate same form ID: equality compares actual object pointers.
        handles[i].m_pObject = new NavMesh(7, 1);
        handles[i]->IncRefCount();
        handles[i]->cell = &interior;
        handles[i]->pNavMeshInfo = &records[i];
        records[i].handle = &handles[i];
    }
    BSSimpleArray<NavMeshPtr> output;
    assert(!Visit(&output, &interior));
    assert(output.Find(handles[0], 0, NavMeshPtrEqual) == ~0u);
    output.AppendValue(handles[0]);
    output.AppendValue(handles[2]);
    output.AppendValue(handles[0]);
    assert(output.Find(handles[0], 1, NavMeshPtrEqual) == 2);
    assert(output.Find(handles[0], 3, NavMeshPtrEqual) == ~0u);
    assert(output.Find(handles[0], ~0u, NavMeshPtrEqual) == ~0u);
    assert(output.Find(handles[1], 0, NavMeshPtrEqual) == ~0u);
    assert(output.Find(handles[1], 0, [](const NavMeshPtr& entry, const NavMeshPtr& key) {
        return entry.GetPtr()->pNavMeshInfo == key.GetPtr()->pNavMeshInfo + 1;
    }) == 1);
    output.Clear(true);
    output.AppendValue(handles[0]);
    NavMeshInfo disabled;
    NavMeshInfo* adjacent[] = {&records[0], &records[1], nullptr, &records[2], &records[3],
                               &records[4], &records[5], &records[1], &disabled};
    NavMeshInfo* preferred[] = {&records[6], &records[7], &records[8]};
    NavMeshInfo* cycle[] = {&records[0]};
    records[0].AdjacentNavMeshes = {adjacent, 9};
    records[0].PreferredAdjacentNavMeshes = {preferred, 3};
    records[1].AdjacentNavMeshes = {cycle, 1};
    handles[6]->cell = &elsewhere;
    handles[7]->overlaps = false;
    assert(Visit(&output, &interior));
    assert(output.GetSize() == 7 && output.SimpleArrayStorage == 8);
    for (unsigned i = 0; i < 6; ++i)
        assert(output.GetAt(i) == handles[i]);
    assert(output.GetAt(6u) == handles[8]);
    output.Clear(true);
    for (const auto& handle : handles)
        assert(handle->GetRefCount() == 1);
}

static void CheckLoadedMeshes()
{
    TESObjectCELL firstCell, secondCell, emptyCell;
    TESObjectCELL* exterior[] = { &secondCell, nullptr, &emptyCell, &firstCell, &secondCell };
    TES world{ &emptyCell, exterior };
    g_TES = &world;
    g_011c3c90.count = 4;
    firstCell.SetNavMeshArray(new NavMeshCollection);
    secondCell.SetNavMeshArray(new NavMeshCollection);
    auto* first = firstCell.GetNavMeshArray();
    auto* second = secondCell.GetNavMeshArray();
    assert(!first->meshes.GetSize() && !first->GetNavMeshAt(0).GetPtr());
    NavMeshPtr a, b;
    a.m_pObject = new NavMesh(1, 2);
    b.m_pObject = new NavMesh(2, 3);
    a->IncRefCount();
    b->IncRefCount();
    first->meshes.AppendValue(a);
    first->meshes.AppendValue(b);
    second->meshes.AppendValue(b);
    assert(!first->GetNavMeshAt(2).GetPtr() && !first->GetNavMeshAt(~0u).GetPtr());
    assert(a->GetRefCount() == 2 && b->GetRefCount() == 3);
    NavMeshInfo infoA, infoB;
    a->pNavMeshInfo = &infoA;
    b->pNavMeshInfo = &infoB;
    {
        BSSimpleArray<NavMeshPtr> detailed;
        PathInfoRecorder info;
        detailed.AppendValue(b);
        info.Add(&infoB);
        world.pInteriorCell = nullptr;
        Merge(0, detailed, info);
        assert(detailed.GetSize() == 1 && info.count == 1);
        Merge(1, detailed, info);
        assert(detailed.GetSize() == 2 && detailed.GetAt(1u) == a);
        assert(info.count == 2 && info.values[0] == &infoB && info.values[1] == &infoA);
        assert(a->GetRefCount() == 3 && b->GetRefCount() == 4);
        world.pInteriorCell = &emptyCell;
    }
    {
        NavMeshPtr retained = first->GetNavMeshAt(1);
        assert(retained.GetPtr() == b.GetPtr() && b->GetRefCount() == 4);
    }
    BSSimpleArray<NavMeshPtr> found;
    using fnv_006d91d0::Pathing_GetAllLoadedNavmeshes;
    assert(Pathing_GetAllLoadedNavmeshes(&found) && !found.GetSize());
    world.pInteriorCell = &firstCell;
    assert(Pathing_GetAllLoadedNavmeshes(&found) && found.GetSize() == 2);
    assert(found.GetAt(0u).GetPtr() == a.GetPtr() && found.GetAt(1u).GetPtr() == b.GetPtr());
    world.pInteriorCell = nullptr;
    assert(Pathing_GetAllLoadedNavmeshes(&found) && found.GetSize() == 5);
    assert(found.GetAt(2u).GetPtr() == b.GetPtr() && found.GetAt(3u).GetPtr() == a.GetPtr());
    assert(found.GetAt(4u).GetPtr() == b.GetPtr());
    assert(a->GetRefCount() == 4 && b->GetRefCount() == 6);
    firstCell.SetNavMeshArray(first);
    firstCell.SetNavMeshArray(nullptr);
    secondCell.SetNavMeshArray(nullptr);
    assert(a->GetRefCount() == 3 && b->GetRefCount() == 4);
    found.Clear(true);
    assert(a->GetRefCount() == 1 && b->GetRefCount() == 1);
    g_TES = nullptr;
}

static void CheckScores()
{
    BSSimpleArray<NavMeshPtr> input(2);
    assert(input.iSize == 2 && !input.pBuffer[0].m_pObject && !input.pBuffer[1].m_pObject);
    auto* first = new NavMesh(100, 2);
    auto* second = new NavMesh(137, 3);  // identical bucket modulo 37
    input.pBuffer[0].m_pObject = first;
    input.pBuffer[1].m_pObject = second;
    first->IncRefCount();
    second->IncRefCount();

    NiPoint3 center;
    center.x = 7; center.y = -9; center.z = 11;
    auto* map = new PathingLOSMap(center, 35.25f);
    map->IncRefCount();
    assert(map->Center.x == 7 && map->Center.y == -9 && map->Center.z == 11 && map->fRadius == 35.25f);
    assert(!map->flag38 && !map->flag39 && !map->pTriangleScores && !map->iTotalTriangleCount);
    assert(!map->iTotalTrianglesSeen && !map->iTotalTrianglesUnseen && !map->NavMeshes.iSize);
    assert(map->NavMeshToOffsetMap.m_uiHashSize == 37);
    NavMeshPtr selected;
    unsigned short tri = 42;
    assert(!map->GetNavMeshAndTriangleForIndex(0, &selected, &tri) && tri == 42);
    assert(!map->GetUnseenNavMeshAndTriangle(&selected, &tri));
    assert(map->BuildNavMeshMap(input));
    assert(map->iTotalTriangleCount == 5 && first->GetRefCount() == 2 && second->GetRefCount() == 2);
    unsigned offset = 99;
    assert(!map->GetMapValue(174, offset) && offset == 99 && !map->HasNavMeshEntry(174));
    assert(map->GetMapValue(137, offset) && offset == 2 && map->HasNavMeshEntry(137));
    assert(map->GetMapValue(100, offset) && offset == 0 && map->HasNavMeshEntry(100));
    assert(map->GetTriangleScore(100) == map->pTriangleScores && !map->GetTriangleScore(174));
    assert(map->GetTriangleScore(137) == map->pTriangleScores + 2);
    for (unsigned i = 0; i < 5; ++i)
    {
        assert(map->pTriangleScores[i] == 0x7f);
        assert(map->GetNavMeshAndTriangleForIndex(i, &selected, &tri));
        assert(selected.m_pObject == (i < 2 ? first : second) && tri == (i < 2 ? i : i - 2));
    }
    assert(!map->GetUnseenNavMeshAndTriangle(&selected, &tri));
    map->pTriangleScores[0] = 5;
    map->pTriangleScores[2] = 0;
    map->pTriangleScores[4] = -3;
    assert(map->GetUnseenNavMeshAndTriangle(&selected, &tri) && selected.m_pObject == second && tri == 0);
    assert(map->GetLOSValue(137, 2) == -3 && map->GetLOSValue(137, 3) == 0x7f);
    assert(map->GetLOSValue(174, 0) == 0x7f);
    map->ClampNonPositiveTextChars();
    assert(map->GetLOSValue(100, 0) == 5 && !map->GetUnseenNavMeshAndTriangle(&selected, &tri));
    map->DecRefCount();
    assert(first->GetRefCount() == 1 && second->GetRefCount() == 2);
}

static void CheckGrowth()
{
    NavMeshPtr source;
    auto* mesh = new NavMesh(1, 0);
    mesh->IncRefCount();
    source.m_pObject = mesh;
    BSSimpleArray<NavMeshPtr> array;
    const NavMeshPtr& value = source;
    for (unsigned i = 0; i < 2049; ++i)
        assert(array.Add(value) == i);
    assert(array.SimpleArrayStorage == 3072 && mesh->GetRefCount() == 2050);
    for (unsigned i = 0; i < array.GetSize(); ++i)
        assert(array.GetAt(i).m_pObject == mesh);
    array.Clear(false);
    assert(!array.iSize && array.SimpleArrayStorage == 3072 && mesh->GetRefCount() == 1);
    array.AppendValue(source);
    assert(mesh->GetRefCount() == 2 && array.iSize == 1);
    array.Clear(true);
    assert(!array.iSize && !array.pBuffer && !array.SimpleArrayStorage && mesh->GetRefCount() == 1);
}

static void CheckDeletingDestructor(unsigned flags)
{
    NiPoint3 point;
    point.x = point.y = point.z = 0;
    auto* map = new PathingLOSMap(point, 0);
    map->NavMeshToOffsetMap.SetAt(1, 0);
    map->NavMeshToOffsetMap.SetAt(1, 1);
    map->pTriangleScores = new char[2];
    assert(map->GetTriangleScore(1) == map->pTriangleScores + 1);
    assert(map->NavMeshToOffsetMap.m_kItemCount.m_uiCount == 1);
    void* scores = map->pTriangleScores;
    void* buckets = map->NavMeshToOffsetMap.m_ppkHashTable;
    assert(FnvMemory::Size(scores) && FnvMemory::Size(buckets));
    assert(map->DestroyAndFree(flags) == map);
    assert(!FnvMemory::Size(scores) && !FnvMemory::Size(buckets));
    if (flags & 1)
        assert(!FnvMemory::Size(map));
    else
    {
        assert(FnvMemory::Size(map) >= sizeof(PathingLOSMap));
        NiMemObject::operator delete(map, sizeof(PathingLOSMap));
    }
}

int main()
{
    assert(FnvMemory::Initialize());
    for (int i = 0; i < 3; ++i)
    {
        CheckLoadedMeshes();
        CheckFindAndVisit();
        CheckScores();
        CheckGrowth();
        CheckDeletingDestructor(0);
        CheckDeletingDestructor(1);
        assert(NiRefObject::ms_lObjectCount == 0);
    }
    std::puts("Win32 LOS: 3 cycles, loaded/merge/neighbor search, colliding offsets/triangle boundaries, 2049 handles, zero live objects.");
}
