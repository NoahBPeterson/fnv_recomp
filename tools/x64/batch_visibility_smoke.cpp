// Win32 CPU-side merge, ownership and render state locks. No actual draw or GPU.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Win32 with active checks required
#endif
#include <cassert>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <float.h>
#include <initializer_list>
#include <limits>
#include <new>
#include "bsbatchrenderer_render_state.h"
#include "fnv_native_allocator.h"
#include "NiBound.h"
#include "NiMatrix3.h"
#include "NiTListItem.h"

enum Event { Ordinary, Sorted, Child, Removed, Destroyed, ZWrite, Bias };
struct Call { Event event; unsigned value; };
static Call calls[40];
static unsigned count;
static void Record(Event event, unsigned value)
{
    assert(count < 40);
    calls[count++] = {event, value};
}
static void Check(std::initializer_list<Call> expected)
{
    assert(count == expected.size());
    unsigned i = 0;
    for (auto entry : expected)
    {
        assert(entry.event == calls[i].event && entry.value == calls[i].value);
        ++i;
    }
    count = 0;
}

unsigned DAT_011f91b8;
bool DAT_011ad80f;
float DAT_01200458;
struct RecordTarget {};
static RecordTarget stateTarget;
struct NiDX9Renderer { RecordTarget* pRenderState; };
static NiDX9Renderer device{&stateTarget};
static auto* DAT_011f9508 = &device;
namespace FnvStartup
{
void SetRenderState(RecordTarget* target, unsigned state, unsigned value)
{
    assert(target == &stateTarget && (state == 14 || state == 195));
    Record(state == 14 ? ZWrite : Bias, value);
}
}

class BSBatchRenderer__GeometryGroup;
class NiTListItem_BSBatchRenderer__GeometryGroup___;
struct NiCamera {
    unsigned char pad[0x68];
    struct { NiMatrix3 m_Rotate; NiPoint3 m_Translate; } m_kWorld;
};
struct ShadowSceneLight;
struct BSShaderPropertyLightSlot { ShadowSceneLight* light; };
struct BSShaderProperty {
    class ShaderPassEntry;
    unsigned char pad[0x1c];
    int iShaderPropertyType;
    unsigned ulFlags[2];
};
struct NiGeometry {
    unsigned char pad[0x20];
    NiBound* m_kWorldBound;
    unsigned char more[0x9c-0x24];
    struct { BSShaderProperty* m_aspProps[7]; } m_PropertyState;
    const NiBound& GetBoundingVolume() const;
    NiBound& GetBoundingVolume() = delete; // Ignore the mutable NiAVObject overload in this path.
};
struct ActiveList {
    unsigned id;
    bool removed;
    void RemoveAll()
    {
        assert(id && !removed);
        removed = true;
        Record(Removed, id);
    }
};
#include "visibility_bodies.inl"

using Group = BSBatchRenderer__GeometryGroup;
using Pass = BSBatchPass::RenderPass;
using Node = NiTListItem<Pass*>;
static NiTPointerAllocator<unsigned> pool;
static_assert(sizeof(Pass) == 0x10 && offsetof(Pass, m_usShaderPassType) == 4);
static_assert(offsetof(NiGeometry, m_PropertyState) == 0x9c);
static_assert(offsetof(BSShaderProperty, ulFlags) == 0x20);

void BSBatchRenderer::RenderBatches(unsigned first, unsigned last, bool alpha)
{
    assert(first == 1 && last == 0x2f1 && alpha);
    assert(!kActivePassIndexList.removed);
    Record(Child, kActivePassIndexList.id);
}
BSBatchRenderer::~BSBatchRenderer()
{
    if (kActivePassIndexList.id)
    {
        assert(kActivePassIndexList.removed);
        Record(Destroyed, kActivePassIndexList.id);
    }
}
void __cdecl ClearPassList(BSBatchRenderer__PassList* list, int alpha)
{
    assert(alpha == 1 && list->Allocator.ItemUpdateArray == 1 && list->pHead == list->pTail);
    Record(Sorted, static_cast<Node*>(list->pHead)->m_element->m_usShaderPassType);
}
static int held;
void __cdecl BSBatchRenderer_RenderPassImmediately(Pass* pass, unsigned id, bool test, bool alpha, bool states)
{
    assert(id == pass->m_usShaderPassType && test && alpha && states);
    auto* property = pass->m_pShaderGeometry->m_PropertyState.m_aspProps[3];
    const int increment = (property->ulFlags[0] & 0x0c000000) ? 1 : 0;
    assert(DAT_011ff9d8[1] == held + increment && DAT_011ff9d8[3] == held + increment);
    Record(Ordinary, id);
}

struct Draw
{
    BSShaderProperty material{};
    NiBound bound;
    NiGeometry geometry{};
    Pass pass;
    Draw(unsigned short id, float depth, float radius = 0)
        : pass(&geometry, id, false, 0, nullptr)
    {
        bound.m_kCenter.x = 30.f;
        bound.m_kCenter.y = depth;
        bound.m_kCenter.z = -25.f;
        bound.m_fRadius = radius;
        geometry.m_kWorldBound = &bound;
        geometry.m_PropertyState.m_aspProps[3] = &material;
    }
};

static Node* Queue(Group& group, Draw& draw)
{
    auto& list = group.PassTextureSlotCollection;
    auto* previous = static_cast<Node*>(list.pTail);
    auto* node = ::new (pool.Allocate()) Node{nullptr, previous, &draw.pass};
    if (previous)
        previous->m_pkNext = node;
    else
        list.pHead = node;
    list.pTail = node;
    ++list.Allocator.ItemUpdateArray;
    ++group.m_usPassCountLocal;
    return node;
}

struct Scene
{
    NiCamera camera{};
    Group ordinary[2]{};
    BSBatchRenderer renderer{};
    Scene()
    {
        auto& r = camera.m_kWorld.m_Rotate.m_pEntry;
        std::memset(r, 0, sizeof(r));
        r[1][0] = r[2][2] = 1;
        r[0][1] = -1;
        camera.m_kWorld.m_Translate.y = 200;
        renderer.pAlphaGroupA[0] = &ordinary[0];
        renderer.pAlphaGroupA[1] = &ordinary[1];
    }
    Group* SortedGroup(unsigned side, float depth, Draw* direct, unsigned child = 0)
    {
        auto* group = new Group{};
        group->m_ucEntryType = direct ? 1 : 0;
        group->m_fProjectionDepth = depth;
        if (direct)
            Queue(*group, *direct);
        if (child)
        {
            group->m_pGroupRenderer = new BSBatchRenderer{};
            group->m_pGroupRenderer->kActivePassIndexList.id = child;
        }
        BSAlphaPool::InsertSorted(renderer.AlphaGroupList[side], group);
        return group;
    }
    void Merge(unsigned side, float cutoff = 0.f, bool closest = false)
    {
        renderer.UpdateVisibility(side, &camera, closest, cutoff);
        const auto& list = ordinary[side].PassTextureSlotCollection;
        assert(ordinary[side].m_usPassCountLocal == list.Allocator.ItemUpdateArray);
        const auto& sorted = renderer.AlphaGroupList[side];
        if (!sorted.m_kItemCount.m_uiCount)
            assert(!sorted.m_pkHead && !sorted.m_pkTail);
        else
            assert(!sorted.m_pkHead->m_pkPrev && !sorted.m_pkTail->m_pkNext);
        assert(DAT_011ff9d8[1] == held && DAT_011ff9d8[3] == held);
    }
};

static void CheckMerge()
{
    Draw a(1, 8), b(2, 4), off(3, 18), near(4, 10), tie(5, 8), next(6, 3);
    Scene scene;
    auto& list = scene.ordinary[0].PassTextureSlotCollection;
    auto* n1 = Queue(scene.ordinary[0], a);
    auto* n2 = Queue(scene.ordinary[0], b);
    auto* untouched = Queue(scene.ordinary[1], off);
    auto* farGroup = scene.SortedGroup(0, 10, &near);
    auto* firstItem = scene.renderer.AlphaGroupList[0].m_pkHead;
    auto* tieGroup = scene.SortedGroup(0, 8, &tie, 21);
    auto* later = scene.SortedGroup(0, 6, nullptr, 22);
    auto* child = later->m_pGroupRenderer;
    scene.SortedGroup(0, 3, &next);
    auto* other = scene.SortedGroup(1, 3, nullptr, 23);
    scene.Merge(0, 9);
    Check({{Sorted, 4}});
    assert(!FnvMemory::Size(farGroup) && FnvMemory::Size(tieGroup));
    assert(pool.Allocate() == firstItem);
    pool.Deallocate(firstItem);
    assert(scene.renderer.AlphaGroupList[0].m_kItemCount.m_uiCount == 3);
    assert(list.pHead == n1 && list.pTail == n2 && !list.m_pCachedListItems);
    scene.Merge(0, 5);
    Check({{Ordinary, 1}, {Sorted, 5}, {Removed, 21}, {Destroyed, 21},
           {Child, 22}, {Removed, 22}, {Destroyed, 22}});
    assert(!FnvMemory::Size(tieGroup) && !FnvMemory::Size(later) && !FnvMemory::Size(child));
    assert(list.pHead == n2 && list.pTail == n2 && !n2->m_pkPrev && list.m_pCachedListItems == n1);
    assert(!n1->m_pkNext && n1->m_element == &a.pass && list.Allocator.ItemUpdateArray == 1);
    scene.Merge(0);
    Check({{Ordinary, 2}, {Sorted, 6}});
    assert(!list.pHead && !list.pTail && !list.Allocator.ItemUpdateArray && list.m_pCachedListItems == n2);
    assert(n2->m_pkNext == n1 && n1->m_pkPrev == n2 && !n2->m_pkPrev);
    assert(scene.ordinary[1].PassTextureSlotCollection.pHead == untouched);
    assert(scene.renderer.AlphaGroupList[1].m_pkHead->m_element == other);
    scene.Merge(1);
    Check({{Ordinary, 3}, {Child, 23}, {Removed, 23}, {Destroyed, 23}});
    list.ResetPassList();
    assert(!list.m_pCachedListItems && pool.Allocate() == n1 && pool.Allocate() == n2);
    pool.Deallocate(n1);
    pool.Deallocate(n2);
}

static void CheckCutoff()
{
    const float threshold = -0.001f;
    const float below = std::nextafter(threshold, -1.f);
    Draw a(10, threshold), b(11, below), c(12, 0), d(13, 0), near(14, 8, 3);
    Scene scene;
    Queue(scene.ordinary[0], a);
    Queue(scene.ordinary[0], b);
    scene.SortedGroup(0, threshold, &c);
    scene.SortedGroup(0, below, &d);
    scene.Merge(0);
    Check({{Ordinary, 10}, {Sorted, 12}});
    assert(scene.ordinary[0].m_usPassCountLocal == 1 && scene.renderer.AlphaGroupList[0].m_kItemCount.m_uiCount == 1);
    scene.Merge(0, -1);
    Check({{Ordinary, 11}, {Sorted, 13}});
    Queue(scene.ordinary[1], near);
    scene.SortedGroup(1, 6, &c);
    scene.Merge(1, 6, true);
    Check({{Sorted, 12}});
    scene.Merge(1, 6);
    Check({{Ordinary, 14}});

    near.geometry.m_kWorldBound = nullptr;
    DAT_011f4288.m_kCenter.y = 5;
    DAT_011f4288.m_fRadius = 2;
    Queue(scene.ordinary[1], near);
    scene.Merge(1, 4, true);
    Check({});
    scene.Merge(1, 4);
    Check({{Ordinary, 14}});
    DAT_011f4288.m_kCenter.y = DAT_011f4288.m_fRadius = 0;
}

static void CheckDrawState()
{
    Draw missing(1, 9), first(2, 8), second(3, 7), valid(4, 6);
    missing.geometry.m_PropertyState.m_aspProps[3] = nullptr;
    first.material.iShaderPropertyType = 0x15;
    second.material.iShaderPropertyType = 0x11;
    first.material.ulFlags[0] = 0x04000000;
    second.material.ulFlags[0] = 0x08000000;
    valid.material.ulFlags[1] = 0x0c000000; // Flags are read only from the first word.
    Scene scene;
    DAT_011f91b8 = 9;
    DAT_011ad80f = true;
    DAT_01200458 = -0.125f;
    auto& group = scene.ordinary[0];
    Queue(group, missing);
    Queue(group, first);
    Queue(group, second);
    Queue(group, valid);
    scene.Merge(0);
    Check({{Ordinary, 4}});
    assert(!group.m_usPassCountLocal && !group.PassTextureSlotCollection.pHead);

    DAT_011f91b8 = 8;
    Queue(group, first);
    scene.Merge(0);
    Check({{ZWrite, 0}, {Bias, 0xbe000000u}, {Ordinary, 2}, {ZWrite, 1}, {Bias, 0}});
    DAT_011ad80f = false;
    Queue(group, second);
    scene.Merge(0);
    Check({{ZWrite, 0}, {Bias, 0}, {Ordinary, 3}, {ZWrite, 1}, {Bias, 0}});

    held = DAT_011ff9d8[1] = DAT_011ff9d8[3] = 2;
    Queue(group, first);
    scene.Merge(0);
    Check({{Ordinary, 2}}); // Locks nest and restore without overriding the outer settings.
    held = DAT_011ff9d8[1] = DAT_011ff9d8[3] = 0;
    DAT_011f91b8 = 0;
}

static void CheckNaN()
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    Draw first(1, 9), second(2, nan), direct(3, 0);
    Scene scene;
    Queue(scene.ordinary[0], first);
    Queue(scene.ordinary[0], second);
    scene.SortedGroup(0, 8, &direct);
    scene.Merge(0);
    Check({{Ordinary, 1}});
    scene.Merge(0);
    Check({});
    assert(scene.ordinary[0].m_usPassCountLocal == 1 && scene.renderer.AlphaGroupList[0].m_kItemCount.m_uiCount == 1);
    second.bound.m_kCenter.y = 7;
    scene.Merge(0, nan);
    Check({});
    scene.Merge(0);
    Check({{Sorted, 3}, {Ordinary, 2}});
    auto* group = scene.SortedGroup(1, nan, &direct);
    scene.Merge(1);
    Check({});
    group->m_fProjectionDepth = 6;
    scene.Merge(1);
    Check({{Sorted, 3}});
}

int main()
{
    assert(FnvMemory::Initialize());
    InitializeShaderBufferTables();
    CheckMerge();
    CheckCutoff();
    CheckDrawState();
    CheckNaN();
    std::puts("Win32: alpha ordering, cache, cutoff, radius, child renderers, locks, skips and NaNs passed");
}
