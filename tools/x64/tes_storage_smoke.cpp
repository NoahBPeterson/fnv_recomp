#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "fnv_native_pointer_pool.inl"
#include "NiTListItem.h"
#include "NiTPointerMap.h"

#include <algorithm>
#include <cstdio>
#include <vector>

class TESObjectCELL;
#include "fnv_native_tes_world_cell_map.inl"
#include <fnv_world_grid.h>
#pragma warning(push)
// The game exposes both (.x, .y, .z) and components[3] through an anonymous union.
#pragma warning(disable: 4201)
#include <NiPoint3.h>
#pragma warning(pop)
#include <fnv_cell_placement.h>
#include <fnv_cell_buffers.h>
#include <fnv_deferred_save.h>
#include <fnv_land_surface.h>
#include <fnv_physics_batch.h>
#include <gridarray.cpp>

namespace {
bool CheckPhysicsBatches()
{
    using namespace FnvPhysics;
    struct Item {
        unsigned releases = 0;
        void removeReference() { ++releases; }
    } first, last;
    Queue<Item, Entities> pending;
    if (pending.entries[0] || pending.entries[Entities-1])
        return false;
    pending.entries[0] = &first;
    pending.entries[Entities-1] = &last;
    pending.count = Entities + 1;
    unsigned depth = 2, finishes = 0, submits = 0;
    unsigned char spent = 0;
    bool ok = true;
    auto submit = [&](Item** start, unsigned n) {
        if (!submits)
            ok = n == 100 && start == pending.entries + Entities - 100 && start[99] == &last;
        else
            ok = ok && n == Entities - 100 && start == pending.entries && start[0] == &first;
        ++submits;
    };
    auto stop = [&](bool partial) {
        StopAdds(depth, pending, partial, 100, spent, submit, [&] { ++finishes; });
    };
    stop(true);
    if (depth != 1 || submits || finishes || spent)
        return false;
    stop(true);
    if (depth || submits != 1 || finishes != 1 || spent != 1 || pending.count != Entities - 100)
        return false;
    depth = 1;
    stop(true); // same frame: skip the tail, but still try the dependent queues
    stop(true); // unpaired partial: nothing
    stop(false); // unpaired full: remaining entities only
    if (submits != 2 || finishes != 2 || pending.count || !ok)
        return false;
    depth = 1;
    stop(false);
    if (submits != 2 || finishes != 3)
        return false;

    struct Entity { void* m_simulationIsland; } attached{&first}, missing{nullptr};
    struct TestConstraint : Item {
        void* m_owner = nullptr;
        Entity* m_entities[2]{};
    } eligible, rejected, owned;
    eligible.m_entities[0] = &attached;
    rejected.m_entities[1] = &missing;
    owned.m_owner = &last;
    Queue<TestConstraint, Constraints> constraints;
    constraints.entries[0] = &eligible;
    constraints.entries[1] = &rejected;
    constraints.entries[Constraints-1] = &owned;
    constraints.count = Constraints + 1;
    unsigned accepted = 0;
    constraints.Consume([&](TestConstraint* item) {
        if (Ready(*item))
        {
            ++accepted;
            ok = ok && item == &eligible;
        }
    });
    if (!ok || accepted != 1 || constraints.count || constraints.entries[0] ||
        constraints.entries[1] || constraints.entries[Constraints-1] ||
        eligible.releases != 1 || owned.releases != 1 || rejected.releases != 1)
        return false;
    float velocity[] = { -0.001f, 0.001f, 0.0f, 5.0f };
    if (Moving(velocity))
        return false;
    velocity[2] = -0.00101f;
    return Moving(velocity);
}

bool CheckLandSurface()
{
    using namespace FnvTES;
    auto mesh = std::make_unique<LandSurface>();
    LandReader reader(mesh.get());
    const unsigned char data[] = {0, 0, 4, 14}; // runtime bits 8 and 0x400 must not leak in
    unsigned char layer[] = {1, 2, 3, 4, 3, 0, 0, 5};
    unsigned char weight[] = {1, 32, 0, 0, 0x3f, 0, 0, 0};
    std::vector<unsigned char> colors(3 * LandHeights::Count, 0);
    colors[3 * 544] = 255;
    if (!reader.Add(Tag('D','A','T','A'), data, sizeof data, true) ||
        !reader.Add(Tag('V','C','L','R'), colors.data(), unsigned(colors.size()), false) ||
        !reader.Add(Tag('A','T','X','T'), layer, sizeof layer, true) ||
        !reader.Add(Tag('V','T','X','T'), weight, sizeof weight, true) ||
        !reader.Finish(-1, 2, -321) || reader.flags != 6)
        return false;
    const auto& ne = mesh->blocks[3];
    if (!ne.paint[5].present || ne.paint[5].id != 0x01020304 || ne.weights[288][5] != 0.5f ||
        ne.weights[288][6] || ne.weights[288][7] || ne.normals[288].z != 1)
        return false;
    const unsigned centers[]{288, 272, 16, 0};
    auto& testBlock = mesh->blocks[1];
    testBlock.base = {0x01000010, true};
    testBlock.paint[0] = {0x81000011, true};
    auto* weights = testBlock.weights[10];
    weights[0] = weights[1] = 0.5f;
    if (mesh->MainTexture(1, 10) != testBlock.base.id)
        return false;
    weights[1] = 0.75f;
    if (mesh->MainTexture(1, 10) != testBlock.paint[0].id ||
        mesh->MainTexture(4, 10) || mesh->MainTexture(1, LandSurface::Count))
        return false;
    weights[2] = 1.f;
    if (mesh->MainTexture(1, 10))
        return false;
    for (unsigned q = 0; q < 4; ++q)
    {
        const auto& p = mesh->blocks[q].positions[centers[q]];
        const auto& c = mesh->blocks[q].colors[centers[q]];
        if (p.x != 0 || p.y != 0 || p.z != -321 || c.r != 1 || c.g != 0 || c.a != 1)
            return false;
    }
    LandSurface::Location loc{};
    if (!mesh->Locate(-2048, 10240, loc) || loc.block != 0 || loc.nearest != 288 ||
        !mesh->Locate(-2047.5f, 10240, loc) || loc.block != 1 || loc.nearest != 272 ||
        !mesh->Locate(-2047.5f, 10240, loc, true) || loc.block != 0 || loc.nearest != 288 ||
        !mesh->Locate(0, 12288, loc) || loc.block != 3 || loc.nearest != 288 ||
        !mesh->Locate(-4096, 8192, loc) || loc.block || loc.nearest ||
        !mesh->Locate(-3950, 8200, loc) || !loc.flip || loc.upper || loc.triangle[0] != 1 ||
        mesh->Locate(1, 8192, loc) || mesh->Locate(-4096, 8191, loc))
        return false;
    LandHeights slope{};
    for (unsigned i = 0; i < LandHeights::Count; ++i)
        slope.values[i] = float(i % 33 + 2 * (i / 33)) * 8;
    slope.low = 0;
    slope.high = 768;
    mesh->Build(&slope, -1, 2, -321, nullptr, nullptr);
    LandSurface::Bounds bounds{};
    for (unsigned q = 0; q < 4; ++q)
        if (!mesh->GetBounds(q, bounds) ||
            bounds.center.x != -3072 + 2048 * int(q % 2) ||
            bounds.center.y != 9216 + 2048 * int(q / 2) ||
            bounds.center.z != 192 + 128 * int(q) ||
            bounds.extent.x != 1024 || bounds.extent.y != 1024 || bounds.extent.z != 192)
            return false;
    if (mesh->GetBounds(4, bounds))
        return false;
    LandReader bad(nullptr);
    if (bad.Add(Tag('V','T','X','T'), weight, sizeof weight, true))
        return false;
    layer[7] = 6;
    if (bad.Add(Tag('A','T','X','T'), layer, sizeof layer, true))
        return false;
    layer[7] = 0;
    layer[4] = 4;
    if (bad.Add(Tag('B','T','X','T'), layer, sizeof layer, true))
        return false;
    layer[4] = 0;
    ++weight[1]; // vertex 289 is one past the last slot
    return bad.Add(Tag('A','T','X','T'), layer, sizeof layer, true) &&
           !bad.Add(Tag('V','T','X','T'), weight, sizeof weight, true);
}

bool CheckHeightField()
{
    using Field = FnvTES::LandHeights;
    unsigned char data[Field::PayloadBytes]{};
    Field field{};
    const float base = 5.75f;
    std::memcpy(data, &base, sizeof base);
    data[4] = 1;
    data[5] = 254; // -2
    data[4 + Field::Side] = 248; // -8 from the first vertex, not the last
    if (field.Decode(nullptr, sizeof data, false) || field.Decode(data, sizeof data - 1, false) ||
        field.Decode(data, sizeof data + 1, false) || !field.Decode(data, sizeof data, false) ||
        field.values[0] != 48 || field.values[1] != 32 || field.values[Field::Side] != -8 ||
        field.high != 48 || field.low != -8)
        return false;
    std::reverse(data, data + 4);
    if (!field.Decode(data, sizeof data, true) || field.values[0] != 48 || field.values[1088] != -8)
        return false;
    std::memset(data, 0xff, 4);
    if (field.Decode(data, sizeof data, false))
        return false;

    // A single peak tests both triangles on both sides of a diagonal change.
    std::memset(data, 0, sizeof data);
    data[4 + Field::Side + 1] = 16;
    data[4 + Field::Side + 2] = 240;
    data[4 + Field::Count - 1] = 8;
    float z = 0;
    return field.Decode(data, sizeof data, false) &&
           field.Sample(96, 32, z) && z == 32 && field.Sample(32, 96, z) && z == 32 &&
           field.Sample(64, 64, z) && z == 64 && field.Sample(160, 32, z) && z == 32 &&
           field.Sample(224, 96, z) && z == 32 && field.Sample(192, 64, z) && z == 64 &&
           field.Sample(128, 128, z) && z == 128 && field.Sample(0, 0, z) && z == 0 &&
           field.Sample(4096, 4096, z) && z == 64 &&
           !field.Sample(-1, 0, z) && !field.Sample(0, 4097, z) && z == 64;
}

bool CheckPlacement()
{
    using namespace FnvTES::Placement;
    NiPoint3 point, rotation;
    if (Begin(-2, 3, false, true, point, rotation) || point.x != -6144 || point.y != 14336 ||
        point.z != 0 || rotation.x != 0 || rotation.y != 0 || rotation.z != 0 ||
        !Begin(-2, 3, false, false, point, rotation) || !Begin(0, 0, true, true, point, rotation))
        return false;
    Candidates choices;
    choices.Apply(point, rotation);
    if (point.x != 2048 || point.y != 2048)
        return false;
    auto add = [&](unsigned id, int type, float value, float expected, float angle) {
        NiPoint3 pos = point, rot = rotation;
        pos.x = value;
        rot.z = -value;
        choices.Reference(id, type, pos, rot);
        choices.Apply(point, rotation);
        return point.x == expected && rotation.z == angle;
    };
    if (!add(0x90, 2, 1, 1, 0) || !add(0x91, 2, 2, 2, 0) ||
        !add(0x92, 32, 3, 3, 0) || !add(0x93, 32, 4, 3, 0) || !choices.NeedsDoor())
        return false;
    NiPoint3 door = point;
    door.x = 5;
    choices.Door(door);
    door.x = 6;
    choices.Door(door);
    if (choices.NeedsDoor() || !add(0x94, 32, 7, 5, 0) || !add(0x3b, 32, 8, 8, 0) ||
        !add(0x34, 32, 9, 9, -9) || !add(0x32, 32, 10, 10, -10) ||
        !add(0x32, 32, 11, 10, -10) || !add(0x34, 32, 12, 10, -10))
        return false;
    RaiseToSurface(point, 6, 8);
    if (point.z != 8)
        return false;
    RaiseToSurface(point, 10, -1);
    RaiseToSurface(point, 2, 3);
    return point.z == 10;
}

// Exercise the game's GridArray shift algorithm with borrowed CELL identities.
// The fixture records detach events without requiring the physics or scene graph.
struct TestGrid final : GridArray
{
    FnvStartup::WorldGridSlots cells{4};
    std::vector<TESObjectCELL*> detached;
    TestGrid() { iDimension = cells.Side(); }
    void Detach(unsigned x, unsigned y) override
    {
        if (auto* cell = cells.Get(x, y)->pCell)
            detached.push_back(cell);
        ClearTileExtraPair(x, y);
    }
    void ClearTileExtraPair(unsigned x, unsigned y) override { cells.Set(x, y, nullptr); }
    void MoveItem(unsigned x, unsigned y, unsigned u, unsigned v) override { cells.Move(x, y, u, v); }
    void SwapTileExtraPair(unsigned x, unsigned y, unsigned u, unsigned v) override { cells.Swap(x, y, u, v); }
};

bool CheckGrid()
{
    using namespace FnvStartup;
    if (GridSide(0) != 5 || GridSide(6) != 7 || GridSide(11) != 11)
        return false;
    try { WorldGridSlots invalid(65535); return false; }
    catch (const std::length_error&) {}
    TestGrid grid;
    auto& slots = grid.cells;
    alignas(void*) unsigned char storage[26][sizeof(void*)]{};
    const auto cell = [&](unsigned i) { return reinterpret_cast<TESObjectCELL*>(storage[i]); };
    if (!grid.SetGridPosition(-8, 4) || grid.SetGridPosition(-8, 4) ||
        slots.Get(5, 0) || slots.Get(0, 5) || slots.Get(~0u, 2) || PlayerStartCell(nullptr, &slots))
        return false;
    for (unsigned x = 0; x < 5; ++x)
        for (unsigned y = 0; y < 5; ++y)
            slots.Set(x, y, cell(x * 5 + y));
    if (PlayerStartCell(nullptr, &slots) != cell(12) || PlayerStartCell(cell(25), &slots) != cell(25) ||
        PlayerStartCell(nullptr, nullptr) || slots.Get(4, 4) - slots.Get(0, 0) != 24)
        return false;
    if (slots.LandCell(-4096.f, 0.f, 0, 0) != slots.Get(1, 2)->pCell ||
        slots.LandCell(-4096.25f, -0.25f, 0, 0) != slots.Get(0, 1)->pCell ||
        slots.LandCell(-32768.f, 16384.f, -8, 4) != slots.Center() ||
        slots.LandCell(12288.f, 0.f, 0, 0) ||
        slots.LandCell(0.f, std::numeric_limits<float>::quiet_NaN(), 0, 0))
        return false;
    grid.SwapTileExtraPair(0, 4, 4, 0);
    if (slots.Get(0, 4)->pCell != cell(20) || slots.Get(4, 0)->pCell != cell(4))
        return false;
    grid.SwapTileExtraPair(0, 4, 4, 0);
    grid.SetGridPosition(-7, 3);
    if (grid.detached.size() != 9 || slots.Center() != cell(16))
        return false;
    grid.SetGridPosition(-8, 4);
    if (grid.detached.size() != 9 || slots.Center() != cell(12))
        return false;
    grid.SetGridPosition(-20, 4);
    if (slots.Center() || grid.detached.size() != 25)
        return false;
    for (unsigned i = 0; i < 25; ++i)
        if (std::count(grid.detached.begin(), grid.detached.end(), cell(i)) != 1)
            return false;
    grid.SetGridPosition(INT_MIN, INT_MAX);
    slots.Set(2, 2, cell(25));
    if (!grid.SetGridPosition(INT_MAX, INT_MIN) || grid.detached.size() != 26 ||
        grid.detached.back() != cell(25) || slots.Center() || grid.SetGridPosition(INT_MAX, INT_MIN))
        return false;
    return true;
}

bool CheckCellBuffers()
{
    using namespace FnvStartup;
    struct Entry {
        int x = 0, y = 0;
        int GetCellGridX() const { return x; }
        int GetCellGridY() const { return y; }
    } values[10];
    auto* a = &values[0];
    auto* b = &values[1];
    auto* c = &values[2];
    auto* d = &values[3];
    Entry* interior[] = {a,b,c};
    unsigned unloaded = 0;
    auto release = [&](Entry* old) { unloaded += old == b && interior[2] == old ? 1u : 100u; };
    PromoteInterior(interior, 3, c, release);
    if (unloaded || interior[0] != c || interior[1] != a || interior[2] != b)
        return false;
    PromoteInterior(interior, 3, d, release);
    if (unloaded != 1 || interior[0] != d || interior[1] != c || interior[2] != a ||
        ContainsCell(interior, 3, b) || !ContainsCell(interior, 3, c))
        return false;

    Entry* exterior[8] = {a,b,c,d,&values[4],&values[5],&values[6],&values[7]};
    if (PromoteExterior(exterior, 8, 2, a, false) || exterior[4] != &values[4] ||
        PromoteExterior(exterior, 8, 2, &values[8], false) != &values[7] ||
        exterior[4] != &values[8] || exterior[7] != &values[6] ||
        PromoteExterior(exterior, 8, 2, &values[8], true) || exterior[0] != &values[8] ||
        exterior[4] != d || exterior[5] != &values[4] || exterior[7] != &values[6])
        return false;
    // The reserved region starts at side squared. Last slot is the eviction candidate.
    values[3].x = INT_MAX;
    values[4] = {-9, 7};
    values[6] = {-10, 7};
    SortQueuedCells(exterior, 8, 2, -10, 7);
    if (exterior[4] != &values[4] || exterior[5] != d || exterior[7] != &values[6])
        return false;
    exterior[3] = nullptr;
    if (PromoteExterior(exterior, 8, 2, &values[9], false) != &values[6] ||
        exterior[0] != &values[9] || exterior[4] != nullptr)
        return false;
    return !PromoteExterior(exterior, 8, UINT_MAX, b, true) && exterior[0] == &values[9];
}

bool CheckWorldCellMap()
{
    // Pure storage check: the entries are opaque, never dereferenced.
    alignas(void*) unsigned char storage[4][sizeof(void*)]{};
    TESObjectCELL* cells[4];
    for (unsigned i = 0; i < 4; ++i)
        cells[i] = reinterpret_cast<TESObjectCELL*>(storage[i]);

    WorldCellMap map(2);
    map.SetAt(0, cells[0]);
    map.SetAt(2, cells[1]); // Collides with key 0.
    map.SetAt(1, cells[2]);
    map.SetAt(2, cells[3]); // Replace without adding an entry.
    TESObjectCELL* result = nullptr;
    if (!FnvTES::LookupSaveID(map, 2, result) || result != cells[3] ||
        !FnvTES::LookupSaveID(map, 0, result) || result != cells[0] ||
        FnvTES::LookupSaveID(map, 4, result) || result != cells[0])
        return false;
    if (map.GetCount() != 3 || !map.GetAt(2, result) || result != cells[3])
        return false;

    unsigned seen = 0;
    auto* position = map.GetFirstPos();
    while (position)
    {
        unsigned key;
        map.GetNext(position, key, result);
        if (key > 2 || (seen & (1u << key)))
            return false;
        auto* expected = key == 0 ? cells[0] : key == 1 ? cells[2] : cells[3];
        if (result != expected)
            return false;
        seen |= 1u << key;
    }
    if (seen != 7 || !map.RemoveAt(2) || map.RemoveAt(2) || map.GetCount() != 2 ||
        !map.GetAt(0, result) || result != cells[0])
        return false;
    map.RemoveAll();
    return !map.GetCount() && !map.GetFirstPos() && !map.GetAt(1, result);
}
}

#include "fnv_area_query.h"

static bool CheckReferenceSearch()
{
    struct Point { float x, y, z; };
    struct Ref {
        Point position;
        const Point* GetPos() const { return &position; }
    } p{{0, 0, 0}}, q{{1, 0, 0}}, edge{{0, 0, 2}};
    struct Link { Ref* m_item; Link* m_pkNext; };
    Link last{&edge, nullptr}, middle{&q, &last}, first{&p, &middle};
    unsigned count = 0;
    auto accept = [&](Ref*) { ++count; return false; };
    if (!FnvArea::References(&first, p.position, 2.f, p.position, 2.f, accept) || count != 2)
        return false;
    count = 0;
    if (!FnvArea::References(&first, p.position, FLT_MAX, q.position, 0.5f, accept) || count != 1)
        return false;
    if (FnvArea::References(&first, p.position, FLT_MAX, q.position, FLT_MAX,
                            [&](Ref* ref) { return ref == &q; }))
        return false;

    struct Grid {
        int ids[10]{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
        int* GetCellAtGridPosition(int x, int y) {
            constexpr int indexes[3][3] = {{1,2,3}, {8,0,4}, {7,6,5}};
            // Center at (-1, 0), with one full ring. A gap at distance
            // two separates the remote cell from the loaded area.
            if (x == 2 && !y)
                return &ids[0];
            if (x < -2 || x > 0 || y < -1 || y > 1)
                return nullptr;
            return &ids[indexes[y + 1][x + 2]];
        }
        int* GetInteriorCell() { return &ids[9]; }
    } world;
    const Point center{-2048, 2048, 0};
    std::vector<int> order;
    auto visit = [&](int* cell) { order.push_back(*cell); return true; };
    FnvArea::Cells(world, center, FLT_MAX, center, FLT_MAX, visit);
    if (order != std::vector<int>{0,1,2,3,4,5,6,7,8,9})
        return false;
    order.clear();
    FnvArea::Cells(world, center, 2048.f, center, FLT_MAX, visit);
    if (order != std::vector<int>{0,9})
        return false;
    order.clear();
    FnvArea::Cells(world, center, 4096.f, center, FLT_MAX, [&](int* id) {
        return visit(id) && *id != 2;
    });
    return order == std::vector<int>{0,1,2};
}

int main()
{
    if (!CheckReferenceSearch())
        return 32;
    std::puts("Area search: two radii, grid order, persistent cell and early stop passed.");
    if (!FnvMemory::Initialize())
        return 1;
    int values[50]{};
    NiTPrimitiveArray<int*> slots(0, 5);
    for (unsigned index = 0; index < 50; ++index)
    {
        values[index] = static_cast<int>(index) + 1;
        slots.Add(&values[index]);
    }
    if (slots.GetSize() != 50 || slots.GetEffectiveSize() != 50 ||
        FnvMemory::Size(slots.GetBase()) < 50 * sizeof(int*))
        return 2;
    for (unsigned index = 0; index < 50; ++index)
        if (slots.GetAt(index) != &values[index])
            return 3;

    slots.SetAt(14, nullptr);
    slots.SetAt(39, nullptr);
    slots.Compact();
    if (slots.GetSize() != 48 || slots.GetEffectiveSize() != 48 ||
        *slots.GetAt(14) != 16 || *slots.GetAt(38) != 41 || *slots.GetAt(47) != 50)
        return 4;
    bool rejected = false;
    try { slots.SetAtGrow(65535, &values[0]); }
    catch (const std::length_error&) { rejected = true; }
    if (!rejected || slots.GetSize() != 48)
        return 5;

    NiTPointerAllocator<unsigned> pool;
    using Node = NiTListItem<int*>;
    static_assert(sizeof(Node) == 3 * sizeof(void*), "Pool slot must hold three native pointers");
    std::vector<Node*> nodes;
    for (unsigned index = 0; index < 4097; ++index)
    {
        auto* node = ::new (pool.Allocate()) Node{nullptr, nullptr, &values[index % 50]};
        nodes.push_back(node);
    }
    for (unsigned index = 0; index < nodes.size(); ++index)
        if (nodes[index]->m_element != &values[index % 50])
            return 6;
    auto* recycled = nodes.back();
    for (auto* node : nodes)
    {
        node->~Node();
        pool.Deallocate(node);
    }
    auto* next = pool.Allocate();
    if (next != recycled)
        return 7;
    pool.Deallocate(next);
    if (!CheckWorldCellMap())
        return 8;
    if (!CheckGrid())
        return 9;
    if (!CheckPlacement())
        return 10;
    if (!CheckHeightField() || !CheckLandSurface())
        return 11;
    static_assert(FnvTES::WithDeferredInit(0x82u, true) == 0x92u);
    static_assert(FnvTES::WithDeferredInit(0x92u, false) == 0x82u);
    if (!CheckPhysicsBatches())
        return 13;
    std::puts("Physics: nested batches, shared frame budget, tail order, constraints and motion passed");
    if (!CheckCellBuffers())
        return 12;
    std::puts("Cell buffers: membership, priority, reuse, eviction, queue bounds and save flags passed");
    std::puts("LAND: signed deltas, endian, malformed layers, weights, shared edges, triangles and snapping passed");
    std::puts("Player placement: grid centers, default setting, marker/door order, rotation and surface limits passed");
    std::puts("World grid: interior/center selection, bounds, bidirectional shift and one detach per cell passed");
    std::printf("TES storage: %zu-byte pointers, 50 entries, compaction and overflow checks, 4097 pooled nodes\n",
                sizeof(int*));
    std::puts("World CELL map: collision chains, replacement, iteration, removal, and cleanup passed");
}
