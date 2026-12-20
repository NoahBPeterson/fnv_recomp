// Win32 CPU-side alpha grouping; no Direct3D device or full renderer startup.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Win32 with active checks required
#endif
#include <cassert>
#include <cfloat>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <limits>
#include <memory>
#include "BSBatchRendererIndex.h"
#include "NiBound.h"
#include "NiMatrix3.h"
#include "NiTListItem.h"
#include "fnv_native_allocator.h"

struct BSBatchRenderer;
class BSBatchRenderer__GeometryGroup;
class NiTListItem_BSBatchRenderer__GeometryGroup___;
class NiCamera {
public:
    unsigned char beforeWorld[0x68];
    struct { NiMatrix3 m_Rotate; NiPoint3 m_Translate; } m_kWorld;
};
class NiGeometry {
public:
    unsigned char beforeBound[0x20];
    NiBound* m_kWorldBound;
    const NiBound& GetBoundingVolume() const;
    NiBound& GetBoundingVolume() = delete;
};
struct ShadowSceneLight;
struct BSShaderPropertyLightSlot { ShadowSceneLight* light; };
class BSShaderProperty { public: class ShaderPassEntry; };
struct BSShaderAccumulator {
    const NiCamera* m_pkCamera;
    bool m_bSortByClosestPoint;
    BSBatchRenderer* pBatchRenderer[2];
    unsigned uiBatchRendererCount;
    void StartGroupingAlphas(const NiBound&, bool);
    void StopGroupingAlphas();
    void SortAlphaPasses();
    void RenderAlphaGeometry(bool);
};
void __cdecl BSBatchRenderer_EndPass();
#include "alpha_bodies.inl"

using Group = BSBatchRenderer__GeometryGroup;
using List = BSAlphaPool::List;
using Slot = NiTListItem<unsigned*>;
static NiTPointerAllocator<unsigned> pool;

static void CheckCachedPassNodes()
{
    unsigned first = 23, second = 31, third = 47;
    auto* a = ::new (pool.Allocate()) Slot{nullptr, nullptr, &first};
    auto* b = ::new (pool.Allocate()) Slot{nullptr, a, &second};
    auto* c = ::new (pool.Allocate()) Slot{nullptr, b, &third};
    a->m_pkNext = b;
    b->m_pkNext = c;
    {
        BSBatchRenderer__PassList list{};
        assert(!list.pHead && !list.pTail && !list.m_pCachedListItems && !list.Allocator.ItemUpdateArray);
        list.pHead = list.pTail = a;
        list.m_pCachedListItems = b;
        list.Allocator.ItemUpdateArray = 1;
        list.ResetPassList();
        assert(list.pHead == a && list.pTail == a && list.Allocator.ItemUpdateArray == 1);
        assert(!list.m_pCachedListItems && !a->m_pkNext && !a->m_pkPrev);
        assert(a->m_element == &first && first == 23);
        assert(pool.Allocate() == c);
        assert(pool.Allocate() == b);
    }
    assert(pool.Allocate() == a);
    pool.Deallocate(a);
    pool.Deallocate(b);
    pool.Deallocate(c);
}

static void CheckOrder(const List& list, std::initializer_list<Group*> expected)
{
    assert(list.m_kItemCount.m_uiCount == expected.size());
    auto* item = list.m_pkHead;
    BSAlphaPool::Item* prev = nullptr;
    for (auto* group : expected)
    {
        assert(item && item->m_pkPrev == prev && item->m_element == group);
        assert(FnvMemory::Size(group) >= sizeof(Group));
        prev = item;
        item = item->m_pkNext;
    }
    assert(!item && prev == list.m_pkTail);
}

static void CheckAlphaSort()
{
    using Pass = BSBatchPass::RenderPass;
    struct Draw {
        NiBound bound;
        NiGeometry geometry{};
        Pass pass;
        Draw(unsigned short id, float y, float radius)
            : pass(&geometry, id, false, 0, nullptr)
        {
            bound.m_kCenter.x = static_cast<float>(id);
            bound.m_kCenter.y = y;
            bound.m_kCenter.z = -15;
            bound.m_fRadius = radius;
            geometry.m_kWorldBound = &bound;
        }
    };
    Draw a(1, 5, 4), b(2, 9, 8), c(3, 9, 2), d(4, -1, 0);
    Draw e(5, 42, 29), f(6, 7, 1), g(7, 4, 0);
    e.geometry.m_kWorldBound = nullptr;
    DAT_011f4288.m_kCenter.y = 4;
    DAT_011f4288.m_fRadius = 2;

    Group ordinary[2]{};
    BSBatchRenderer renderer{};
    for (unsigned side = 0; side < 2; ++side)
        renderer.pAlphaGroupA[side] = &ordinary[side];
    auto enqueue = [&](unsigned side, Draw& draw) {
        auto& group = ordinary[side];
        auto& list = group.PassTextureSlotCollection;
        auto* last = static_cast<BatchPassNode*>(list.pTail);
        auto* node = ::new (pool.Allocate()) BatchPassNode{nullptr, last, &draw.pass};
        if (last)
            last->m_pkNext = node;
        else
            list.pHead = node;
        list.pTail = node;
        ++list.Allocator.ItemUpdateArray;
        ++group.m_usPassCountLocal;
        return node;
    };
    auto check = [&](unsigned side, std::initializer_list<Draw*> expected) {
        auto& group = ordinary[side];
        auto& list = group.PassTextureSlotCollection;
        assert(group.m_usPassCountLocal == expected.size() && list.Allocator.ItemUpdateArray == expected.size());
        assert(!list.m_pCachedListItems);
        auto* next = static_cast<BatchPassNode*>(list.pHead);
        BatchPassNode* prev = nullptr;
        for (auto* draw : expected) {
            assert(next && next->m_pkPrev == prev && next->m_element == &draw->pass);
            prev = next;
            next = next->m_pkNext;
        }
        assert(!next && list.pTail == prev);
    };

    auto* tail = enqueue(0, a);
    auto* unused = ::new (pool.Allocate()) BatchPassNode{nullptr, tail, nullptr};
    tail->m_pkNext = unused;
    ordinary[0].PassTextureSlotCollection.m_pCachedListItems = unused;
    renderer.SortAlphaPasses(nullptr, false); // No comparison for a singleton or empty list.
    check(0, {&a});
    check(1, {});
    assert(enqueue(0, b) == unused);
    enqueue(0, d);
    enqueue(0, c);
    enqueue(0, e);
    enqueue(1, g);
    enqueue(1, f);

    NiCamera camera{};
    auto& r = camera.m_kWorld.m_Rotate.m_pEntry;
    r[0][0] = r[2][0] = 0;
    r[1][0] = 1;
    camera.m_kWorld.m_Translate.y = -1000;
    BSShaderAccumulator accum{&camera, false, {&renderer, nullptr}, 1};
    accum.SortAlphaPasses();
    check(0, {&b, &c, &a, &e, &d}); // Original order at depth 9.
    check(1, {&f, &g});
    assert(renderer.ComputeAlphaDepth(0, &camera, false) == 9);
    accum.m_bSortByClosestPoint = true;
    accum.SortAlphaPasses();
    check(0, {&c, &e, &b, &a, &d}); // b precedes a after the previous sort.
    check(1, {&f, &g});
    assert(renderer.ComputeAlphaDepth(0, &camera, true) == 7);

    NiCamera other{};
    auto& x = other.m_kWorld.m_Rotate.m_pEntry;
    x[0][0] = 1;
    x[1][0] = x[2][0] = 0;
    // Both renderers must be visited, including the empty one's cached list.
    BSBatchRenderer empty{};
    Group emptyGroups[2]{};
    for (unsigned side = 0; side < 2; ++side)
        empty.pAlphaGroupA[side] = &emptyGroups[side];
    auto& cache = emptyGroups[1].PassTextureSlotCollection.m_pCachedListItems;
    cache = ::new (pool.Allocate()) BatchPassNode{};
    accum = {&other, false, {&empty, &renderer}, 2};
    accum.SortAlphaPasses();
    assert(!cache);
    check(0, {&d, &c, &b, &a, &e});
    check(1, {&g, &f});
    f.bound.m_kCenter.x = std::numeric_limits<float>::quiet_NaN();
    Pass* passF = &f.pass;
    Pass* passG = &g.pass;
    // The PC comparator returns -1 for unordered operands, in either order.
    assert(CompareSortPassesByDepth(&passF, &passG) == -1);
    assert(CompareSortPassesByDepth(&passG, &passF) == -1);
    DAT_011f4288.m_kCenter.y = DAT_011f4288.m_fRadius = 0;
}

static void QueuePass(Group* group)
{
    auto& list = group->PassTextureSlotCollection;
    // The release path owns the node, not its borrowed draw payload.
    static unsigned draw = 99;
    list.pHead = list.pTail = ::new (pool.Allocate()) Slot{nullptr, nullptr, &draw};
    list.Allocator.ItemUpdateArray = group->m_usPassCountLocal = 1;
}

static void CheckGrouping()
{
    NiCamera camera{};
    auto& matrix = camera.m_kWorld.m_Rotate.m_pEntry;
    for (auto& row : matrix)
        for (auto& value : row)
            value = 0;
    matrix[0][1] = -1;
    matrix[1][0] = matrix[2][2] = 1;
    camera.m_kWorld.m_Translate.x = 101;
    camera.m_kWorld.m_Translate.y = 102;
    camera.m_kWorld.m_Translate.z = 103;
    NiBound bound;
    bound.m_kCenter.x = 2;
    bound.m_kCenter.y = 7;
    bound.m_kCenter.z = 17;
    bound.m_fRadius = 3;
    BSBatchRenderer other{}, renderer{};
    Group defaultGroups[2]{};
    renderer.pAlphaGroupA[0] = &defaultGroups[0];
    renderer.pAlphaGroupA[1] = &defaultGroups[1];
    BSShaderAccumulator accum{nullptr, true, {&other, &renderer}, 2};
    BSBatchRendererIndex = 3; // Every start/stop must select 3 % 2.
    auto& lists = renderer.AlphaGroupList;
    auto& active = renderer.pCurrentAlphaGroup;
    auto stop = [&] {
        accum.StopGroupingAlphas();
        assert(!renderer.iGroupingAlphas && !renderer.bAlphaGroupZPrePass);
        assert(!active[0] && !active[1]);
    };
    accum.StartGroupingAlphas(bound, true);
    assert(renderer.iGroupingAlphas == 1 && !active[0] && !active[1]);
    assert(!renderer.bAlphaGroupZPrePass);
    stop();
    stop(); // Unbalanced final stop must not underflow.
    CheckOrder(lists[0], {});
    CheckOrder(lists[1], {});

    accum.m_pkCamera = &camera;
    struct Pair { Group* left; Group* right; };
    auto start = [&](float y, bool zPrepass, bool closest) {
        bound.m_kCenter.y = y;
        accum.m_bSortByClosestPoint = closest;
        accum.StartGroupingAlphas(bound, zPrepass);
        assert(renderer.iGroupingAlphas == 1 && renderer.bAlphaGroupZPrePass == zPrepass);
        assert(active[0] && active[1] && active[0] != active[1]);
        for (auto* group : active)
        {
            assert(FnvMemory::Size(group) >= sizeof(Group));
            assert(group->auiGroupKey == 0x2f7 && !group->m_pGroupRenderer);
            assert(group->m_ucEntryType == (zPrepass ? 0 : 1));
            assert(group->m_fProjectionDepth == (closest ? y - 3 : y));
            assert(!group->m_usPassCountLocal);
            const auto& slots = group->PassTextureSlotCollection;
            assert(!slots.pHead && !slots.pTail && !slots.m_pCachedListItems);
            assert(!slots.Allocator.ItemUpdateArray);
        }
        return Pair{active[0], active[1]};
    };

    auto empty = start(7, true, true);
    bound.m_kCenter.y = 99;
    accum.StartGroupingAlphas(bound, false);
    assert(renderer.iGroupingAlphas == 2 && renderer.bAlphaGroupZPrePass);
    accum.StopGroupingAlphas();
    assert(renderer.iGroupingAlphas == 1 && renderer.bAlphaGroupZPrePass);
    assert(active[0] == empty.left && active[1] == empty.right);
    CheckOrder(lists[0], {empty.left});
    CheckOrder(lists[1], {empty.right});
    stop();
    assert(!FnvMemory::Size(empty.left) && !FnvMemory::Size(empty.right));
    CheckOrder(lists[0], {});
    CheckOrder(lists[1], {});
    assert(!other.iGroupingAlphas);

    // Exercise all terms of the dot product with a different first column.
    matrix[0][0] = 0.25f;
    matrix[1][0] = -0.5f;
    matrix[2][0] = 0.75f;
    bound.m_kCenter.y = 7;
    accum.m_bSortByClosestPoint = false;
    accum.StartGroupingAlphas(bound, false);
    auto* first = active[0];
    auto* second = active[1];
    assert(first && second && first->m_fProjectionDepth == 9.75f && second->m_fProjectionDepth == 9.75f);
    stop();
    assert(!FnvMemory::Size(first) && !FnvMemory::Size(second));
    matrix[0][0] = matrix[2][0] = 0;
    matrix[1][0] = 1;

    // Preserved draw on just one side; the other side is released immediately.
    auto mid = start(7, false, true); // 4
    QueuePass(mid.left);
    stop();
    assert(!FnvMemory::Size(mid.right));
    CheckOrder(lists[0], {mid.left});
    CheckOrder(lists[1], {});
    auto high = start(11, true, false);
    QueuePass(high.left);
    QueuePass(high.right);
    stop();
    auto equal = start(4, false, false);
    QueuePass(equal.left);
    stop();
    assert(!FnvMemory::Size(equal.right));
    CheckOrder(lists[0], {high.left, mid.left, equal.left});
    CheckOrder(lists[1], {high.right});
    BSAlphaPool::Remove(lists[0], high.right); // Identity mismatch.
    for (float depth : {12.0f, 6.0f, -3.0f})
    {
        auto transient = start(depth, true, false);
        if (depth > 11)
            CheckOrder(lists[0], {transient.left, high.left, mid.left, equal.left});
        else if (depth > 4)
            CheckOrder(lists[0], {high.left, transient.left, mid.left, equal.left});
        else
            CheckOrder(lists[0], {high.left, mid.left, equal.left, transient.left});
        stop();
        assert(!FnvMemory::Size(transient.left) && !FnvMemory::Size(transient.right));
        CheckOrder(lists[0], {high.left, mid.left, equal.left});
        CheckOrder(lists[1], {high.right});
    }
    QueuePass(&defaultGroups[0]);
    QueuePass(&defaultGroups[1]);
    renderer.ClearAlphaLists(0);
    assert(!defaultGroups[0].m_usPassCountLocal && defaultGroups[1].m_usPassCountLocal == 1);
    auto& defaultPasses = defaultGroups[0].PassTextureSlotCollection;
    assert(!defaultPasses.pHead && !defaultPasses.pTail && !defaultPasses.Allocator.ItemUpdateArray);
    assert(defaultPasses.m_pCachedListItems);
    CheckOrder(lists[0], {});
    assert(!FnvMemory::Size(high.left) && !FnvMemory::Size(mid.left) && !FnvMemory::Size(equal.left));
    CheckOrder(lists[1], {high.right});
    renderer.ClearAlphaLists(1);
    CheckOrder(lists[1], {});
    assert(!FnvMemory::Size(high.right));
    renderer.ClearAlphaLists(1);
    assert(!defaultGroups[1].PassTextureSlotCollection.m_pCachedListItems);
    CheckOrder(other.AlphaGroupList[0], {});
    CheckOrder(other.AlphaGroupList[1], {});
    assert(!other.iGroupingAlphas && !other.pCurrentAlphaGroup[0] && !other.pCurrentAlphaGroup[1]);
    BSBatchRendererIndex = 0;
}

// At the draw boundary consume one expected head per call, without starting
// D3D. Selection, recomputing the depths and cleanup are the real methods.
struct ExpectedDraw {
    BSBatchRenderer* renderer;
    float depth, otherDepth;
    Group* sorted; // nullptr = ordinary pass
};
static const NiCamera* expectedCamera;
static int expectedSide;
static bool expectedClosest;
static const ExpectedDraw* draws;
static unsigned drawCount, drawIndex, endCalls;

void __cdecl BSBatchRenderer_EndPass()
{
    assert(endCalls < 2 && drawIndex == (endCalls ? drawCount : 0));
    ++endCalls;
}

void BSBatchRenderer::UpdateVisibility(int side, const NiCamera* camera, bool closest, float maxDist)
{
    assert(endCalls == 1 && drawIndex < drawCount);
    assert(camera == expectedCamera && closest == expectedClosest && side == expectedSide);
    const auto& expected = draws[drawIndex++];
    assert(expected.renderer == this && maxDist == expected.otherDepth);
    assert(ComputeAlphaDepth(side, camera, closest) == expected.depth);
    if (auto* group = expected.sorted)
    {
        auto& list = AlphaGroupList[side];
        assert(list.m_pkHead && list.m_pkHead->m_element == group);
        BSAlphaPool::Remove(list, group);
        delete group;
        assert(!FnvMemory::Size(group));
    }
    else
    {
        auto* ordinary = pAlphaGroupA[side];
        assert(ordinary->m_usPassCountLocal == 1);
        --ordinary->m_usPassCountLocal; // ClearAlphaLists will recycle the pass.
    }
}

static void Render(BSShaderAccumulator& accum, bool side, std::initializer_list<ExpectedDraw> order)
{
    expectedCamera = accum.m_pkCamera;
    expectedSide = side;
    expectedClosest = accum.m_bSortByClosestPoint;
    draws = order.begin();
    drawCount = order.size();
    drawIndex = endCalls = 0;
    accum.RenderAlphaGeometry(side);
    assert(endCalls == 2 && drawIndex == drawCount);
    draws = nullptr;
    for (unsigned i = 0; i < accum.uiBatchRendererCount; ++i)
    {
        auto* renderer = accum.pBatchRenderer[i];
        CheckOrder(renderer->AlphaGroupList[side], {});
        assert(!renderer->pCurrentAlphaGroup[side]);
        assert(!renderer->pAlphaGroupA[side]->PassTextureSlotCollection.pHead);
    }
}

static void CheckRenderSelection()
{
    NiCamera camera{};
    auto& axis = camera.m_kWorld.m_Rotate.m_pEntry;
    axis[0][0] = 0;
    axis[1][0] = 1;
    axis[2][0] = 0;
    camera.m_kWorld.m_Translate.x = 200;
    camera.m_kWorld.m_Translate.y = 300;
    camera.m_kWorld.m_Translate.z = 400;
    BSBatchRenderer a{}, b{};
    Group defaults[4]{};
    for (unsigned side = 0; side < 2; ++side)
    {
        a.pAlphaGroupA[side] = &defaults[side];
        b.pAlphaGroupA[side] = &defaults[side + 2];
    }
    BSShaderAccumulator accum{&camera, true, {&a, nullptr}, 1};
    assert(a.ComputeAlphaDepth(0, &camera, true) == -FLT_MAX);
    Render(accum, false, {});

    NiBound bound;
    bound.m_kCenter.x = -7;
    bound.m_kCenter.z = 20;
    bound.m_fRadius = 2;
    auto sorted = [&](BSBatchRenderer& renderer, unsigned side, float depth) {
        bound.m_kCenter.y = depth + 2;
        renderer.AddSortedGroup(bound, false, &camera, true);
        auto* group = renderer.pCurrentAlphaGroup[side];
        assert(group && group->m_fProjectionDepth == depth);
        QueuePass(group);
        renderer.ReleaseGeometryGroups();
        return group;
    };
    auto* untouched = sorted(a, 0, 13);
    auto* single = sorted(a, 1, -3);
    Render(accum, true, {{&a, -3, -FLT_MAX, single}});
    CheckOrder(a.AlphaGroupList[0], {untouched});

    auto* secondUntouched = sorted(b, 0, 14);
    auto* left = sorted(a, 1, 8);
    auto* right = sorted(b, 1, 7);
    NiBound ordinaryBounds[2];
    NiGeometry geometry[2]{};
    BSBatchPass::RenderPass passes[2]{{geometry, 1, false, 0, nullptr}, {geometry + 1, 2, false, 0, nullptr}};
    for (unsigned i = 0; i < 2; ++i)
    {
        auto& ordinary = ordinaryBounds[i];
        ordinary.m_kCenter.x = 19;
        ordinary.m_kCenter.y = i ? 11.0f : 9.0f;
        ordinary.m_kCenter.z = -2;
        ordinary.m_fRadius = 3;
        geometry[i].m_kWorldBound = &ordinary;
        auto* group = (i ? b : a).pAlphaGroupA[1];
        auto& list = group->PassTextureSlotCollection;
        list.pHead = list.pTail = ::new (pool.Allocate()) BatchPassNode{nullptr, nullptr, &passes[i]};
        list.Allocator.ItemUpdateArray = group->m_usPassCountLocal = 1;
    }
    assert(a.ComputeAlphaDepth(1, &camera, false) == 9);
    assert(b.ComputeAlphaDepth(1, &camera, false) == 11);
    assert(a.ComputeAlphaDepth(1, &camera, true) == 8); // max(sorted 8, ordinary 6)
    assert(b.ComputeAlphaDepth(1, &camera, true) == 8); // max(sorted 7, ordinary 8)
    accum.pBatchRenderer[1] = &b;
    accum.uiBatchRendererCount = 2;
    Render(accum, true, {{&b, 8, 8, nullptr}, {&a, 8, 7, left},
                         {&b, 7, 6, right}, {&a, 6, -FLT_MAX, nullptr}});
    CheckOrder(a.AlphaGroupList[0], {untouched});
    CheckOrder(b.AlphaGroupList[0], {secondUntouched});
    accum.m_bSortByClosestPoint = false;
    Render(accum, false, {{&b, 14, 13, secondUntouched}, {&a, 13, -FLT_MAX, untouched}});
}

int main()
{
    assert(FnvMemory::Initialize());
    void* before[32]{};
    for (void*& slot : before)
        slot = pool.Allocate();
    for (void* slot : before)
        pool.Deallocate(slot);
    CheckCachedPassNodes();
    CheckAlphaSort();
    CheckGrouping();
    CheckRenderSelection();
    void* after[32]{};
    for (void*& slot : after)
    {
        slot = pool.Allocate();
        unsigned matches = 0;
        for (void*& previous : before)
            if (slot == previous)
            {
                previous = nullptr;
                ++matches;
            }
        assert(matches == 1);
    }
    for (void* slot : after)
        pool.Deallocate(slot);
    std::puts("Win32 alpha groups: TLS routing, camera projection, nesting, retained draws, "
              "stable sort on both sides, one/two renderer selection, ties, cache order and 32/32 pool slots passed");
}
