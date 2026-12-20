#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include "fnv_x64.h"
#include <windows.h>
#include "NiTListItem.h"
#include "BSShaderLightingProperty.h"
#include "ShadowSceneLight.h"
#include "ShadowSceneNode.h"
#include "ShadowSceneGlobals.h"
#include "RecursiveSpinLock.h"
#include "NiLight.h"
#include "NiTriBasedGeom.h"
#include "fnv_native_pointer_pool.inl"
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <cstdio>
#include <cstring>

#if !defined(_M_IX86) || defined(NDEBUG)
#error Requires a Win32 build with assertions enabled
#endif

#include "active_lights.inl"

// Only the nonvirtual queries run here. Supply aligned object images, not
// rendering hardware, unrelated vtables, or substitute method definitions.
template <class T> struct Image
{
    alignas(T) unsigned char bytes[sizeof(T)]{};
    T* get() { return reinterpret_cast<T*>(bytes); }
};

static void checkOrdering()
{
    Image<ShadowSceneNode> scene, ignored;
    DAT_011f91c8[0] = scene.get();
    DAT_011f91c8[1] = ignored.get();
    scene.get()->kEyePosition.x = 101.0f;
    scene.get()->kLightingOffset.x = 3.0f;
    NiBound bound;
    bound.m_kCenter.x = 1.0f;
    bound.m_kCenter.y = 0.0f;
    bound.m_kCenter.z = 0.0f;
    bound.m_fRadius = 2.0f;
    Image<NiLight> lights[4];
    Image<ShadowSceneLight> slots[4];
    const float positions[] = {8, 4, 4, 2};
    LightingPropertyNode nodes[4]{};
    for (int i = 0; i < 4; ++i) {
        lights[i].get()->m_kWorld.m_Translate.x = positions[i];
        lights[i].get()->m_kSpec.r = 2.0f;
        slots[i].get()->spLight.m_pObject = lights[i].get();
        nodes[i].m_element = slots[i].get();
        if (i)
            nodes[i].m_pkPrev = &nodes[i-1];
        if (i < 3)
            nodes[i].m_pkNext = &nodes[i+1];
    }
    Image<BSShaderLightingProperty> storage;
    auto* property = storage.get();
    ShadowSceneLightPointerList list{};
    property->iLastRenderPassState = 57;
    property->SortShadowSceneLights(bound);
    assert(property->iLastRenderPassState == 57);
    list = {nodes, nodes + 3, 4};
    property->lLightList = list;
    property->kLightListFence = nodes + 1;
    property->SortShadowSceneLights(bound);
    assert(property->iLastRenderPassState == 0);
    auto verify = [&]() {
        list = property->lLightList;
        assert(list.count == 4 && list.head == nodes + 3 && list.tail == nodes);
        assert(property->kLightListFence == nodes + 1);
        const int order[] = {3, 1, 2, 0};
        for (int i = 0; i < 4; ++i) {
            const auto& node = nodes[order[i]];
            assert(node.m_pkPrev == (i ? &nodes[order[i-1]] : nullptr));
            assert(node.m_pkNext == (i < 3 ? &nodes[order[i+1]] : nullptr));
            assert(node.m_element->fLuminance == positions[order[i]] / 2.0f);
        }
    };
    verify();
    property->iLastRenderPassState = 81;
    slots[0].get()->fLuminance = -7.0f;
    property->SortShadowSceneLights(bound);
    assert(property->iLastRenderPassState == 81);
    verify();

    ShadowSceneLight* array[] = {slots[3].get(), slots[1].get(), slots[0].get(), slots[2].get(), nullptr};
    std::qsort(array, 4, sizeof(*array), CompareSceneLightLuminance);
    assert(array[0]->fLuminance == 4 && array[1]->fLuminance == 2 &&
           array[2]->fLuminance == 2 && array[3]->fLuminance == 1 && !array[4]);
    array[3]->fLuminance = std::numeric_limits<float>::quiet_NaN();
    assert(CompareSceneLightLuminance(array, array + 3) == 0);
    assert(CompareSceneLightLuminance(array + 3, array) == 0);
    auto* source = lights[0].get();
    source->m_kWorld.m_Translate.x = -2;
    source->m_kWorld.m_Translate.y = 3;
    source->m_kWorld.m_Translate.z = 4;
    assert(array[0]->GetLuminanceToBound(bound) == 1.5f && array[0]->fLuminance == 1.5f);
    source->m_kSpec.r = 0;
    assert(std::isinf(array[0]->GetLuminanceToBound(bound)));
    source->m_kSpec.r = 2;
    source->m_kWorld.m_Translate.y = source->m_kWorld.m_Translate.z = 0;
    scene.get()->kLightingOffset.x = 1;
    bound.m_kCenter.x = source->m_kWorld.m_Translate.x = 16777216.0f;
    assert(array[0]->GetLuminanceToBound(bound) == -1.0f); // add first, round, then subtract
    DAT_011f91c8[0] = DAT_011f91c8[1] = nullptr;
    std::puts("Win32 light keys, stable list, cache reset, scene order and endpoints passed");
}

static void checkFences()
{
    Image<BSShaderLightingProperty> storage;
    auto* property = storage.get();
    auto& list = property->lLightList;
    Image<ShadowSceneLight> oldImage, keptImage, newImage, markerImage;
    auto* old = oldImage.get();
    auto* kept = keptImage.get();
    auto* added = newImage.get();
    auto* marker = markerImage.get();
    old->bCastShadow = true;
    old->m_uiRefCount = kept->m_uiRefCount = added->m_uiRefCount = 11;
    property->iShaderPropertyType = 1;
    property->iLastRenderPassState = 77;
    property->AttachLight(old, nullptr);
    assert(property->bLightListChanged && property->iLastRenderPassState == 0);
    property->AttachLight(kept, nullptr);
    property->AttachLight(kept, nullptr);
    assert(list.count == 2 && list.head->m_element == old && list.tail->m_element == kept);

    // Supply the sentinel identity as an input; the global constructor and
    // the renderer are not part of this isolated test.
    list.InsertBefore(list.head, marker);
    property->kLightListFence = list.head;
    property->bLightListChanged = false;
    property->iLastRenderPassState = 99;
    property->AttachLight(kept, nullptr);
    assert(list.count == 3 && list.head->m_element == kept && !property->bLightListChanged);
    property->AttachLight(added, nullptr);
    assert(property->bLightListChanged && list.count == 4 && list.tail->m_element == old);
    assert(list.head->m_pkNext->m_element == added && list.tail->m_pkPrev == property->kLightListFence);
    property->bLightListChanged = false;
    property->RemoveLight(old);
    assert(list.count == 4 && property->iLastRenderPassState == 99 && !property->bLightListChanged);

    Image<NiTriBasedGeom> geomImage, otherImage;
    auto* geom = geomImage.get();
    auto* other = otherImage.get();
    geom->m_uiRefCount = other->m_uiRefCount = 7;
    geom->m_PropertyState.m_aspProps[NiProperty::SHADE] = property;
    old->lGeomList.AddHead(NiPointer<NiTriBasedGeom>(geom));
    assert(geom->m_uiRefCount == 8);
    property->RemoveFencedLights(geom);
    assert(geom->m_uiRefCount == 7 && !old->lGeomList.m_pkHead && !old->lGeomList.m_pkTail);
    assert(!property->kLightListFence && property->bLightListChanged && !property->iLastRenderPassState);
    assert(list.count == 2 && list.head->m_element == kept && list.tail->m_element == added);
    assert(!list.head->m_pkPrev && !list.tail->m_pkNext && list.tail->m_pkPrev == list.head);
    property->iLastRenderPassState = 91;
    list.InsertBefore(nullptr, marker);
    property->kLightListFence = list.tail;
    property->bLightListChanged = false;
    property->RemoveFencedLights(geom);
    assert(!property->bLightListChanged && property->iLastRenderPassState == 91 && list.count == 2);

    // The reverse list trims starting *at* the fence, not after it.
    kept->lGeomList.AddHead(NiPointer<NiTriBasedGeom>(geom));
    kept->lGeomList.AddHead(NiPointer<NiTriBasedGeom>(other));
    kept->kGeomListFence = kept->lGeomList.m_pkHead;
    kept->lGeomList.AddHead(NiPointer<NiTriBasedGeom>(other));
    assert(geom->m_uiRefCount == 8 && other->m_uiRefCount == 9);
    kept->RemoveUnusedGeom();
    assert(!kept->kGeomListFence && kept->lGeomList.m_kItemCount.m_uiCount == 1);
    assert(geom->m_uiRefCount == 7 && other->m_uiRefCount == 8);
    assert(kept->lGeomList.m_pkHead == kept->lGeomList.m_pkTail);
    assert(list.count == 1 && list.head == list.tail && list.head->m_element == added);
    assert(property->bLightListChanged && property->iLastRenderPassState == 91);
    kept->lGeomList.RemoveAll();
    assert(other->m_uiRefCount == 7);
    list.RemoveAll();
    assert(!list.count && !list.head && !list.tail);
    assert(old->m_uiRefCount == 11 && kept->m_uiRefCount == 11 && added->m_uiRefCount == 11);
    std::puts("Win32 light lists: movement, cache, trim callbacks, references and pooled release passed");
}

static void checkQueuedOwnership()
{
    Image<ShadowSceneNode> scene;
    Image<ShadowSceneLight> first, second;
    auto* owner = scene.get();
    auto* a = first.get();
    auto* b = second.get();
    a->m_uiRefCount = 7;
    b->m_uiRefCount = 9;
    auto& add = owner->lLightQueueAdd;
    auto& active = owner->lLightList;
    auto& remove = owner->lLightQueueRemove;
    for (int round = 0; round < 3; ++round)
    {
        add.AddTail(a);
        add.AddTail(b);
        assert(add.m_pkHead->m_pkNext == add.m_pkTail && add.m_pkTail->m_pkPrev == add.m_pkHead);
        assert(!add.m_pkHead->m_pkPrev && !add.m_pkTail->m_pkNext && add.m_kItemCount.m_uiCount == 2);
        assert(a->m_uiRefCount == 8 && b->m_uiRefCount == 10);
        active.AddTail(add.m_pkHead->m_element);
        assert(a->m_uiRefCount == 9);
        add.RemoveAll();
        assert(!add.m_pkHead && !add.m_pkTail && !add.m_kItemCount.m_uiCount);
        assert(active.m_pkHead->m_element.m_pObject == a && a->m_uiRefCount == 8 && b->m_uiRefCount == 9);

        auto& lock = g_shadowLightQueueLock;
        lock.Lock(nullptr);
        owner->bAllowLightRemoveQueues = false;
        owner->QueueLightRemoval(a);
        owner->bAllowLightRemoveQueues = true;
        owner->QueueLightRemoval(nullptr);
        assert(!remove.m_pkHead && a->m_uiRefCount == 8);
        owner->QueueLightRemoval(a);
        assert(remove.m_pkHead == remove.m_pkTail && remove.m_pkHead->m_element.m_pObject == a);
        assert(a->m_uiRefCount == 9 && lock.m_uiRecursionCount == 1);
        assert(lock.m_uiOwningThreadID == GetCurrentThreadId() && !g_shadowObjectQueueLock.m_uiOwningThreadID);
        lock.Unlock();
        assert(!lock.m_uiOwningThreadID && !lock.m_uiRecursionCount);
        RemoveLightObjects(owner, 0, nullptr);
        RemoveLightObjects(owner, 0, a);
        assert(owner->lLightQueueUpdate.m_kItemCount.m_uiCount == 1 && a->m_uiRefCount == 10);
        active.RemoveAll();
        owner->lLightQueueUpdate.RemoveAll();
        assert(a->m_uiRefCount == 8);
        remove.RemoveAll();
        remove.RemoveAll();
        assert(a->m_uiRefCount == 7 && b->m_uiRefCount == 9);
    }
    std::puts("Win32 scene queues: active handoff, update, removal gate and nested lock passed");
}

int main()
{
    checkQueuedOwnership();
    checkOrdering();
    checkFences();
    Image<BSShaderLightingProperty> manager;
    auto* property = manager.get();
    Image<NiLight> normal, hidden;
    normal.get()->m_uFlags = 0x100;
    hidden.get()->m_uFlags = 0x101;
    Image<ShadowSceneLight> detached, disabled, casting, first, second;
    detached.get()->usFrustumCull = 0xff; // detached with null spLight
    disabled.get()->spLight.m_pObject = hidden.get();
    casting.get()->spLight.m_pObject = normal.get();
    casting.get()->bCastShadow = true;
    first.get()->spLight.m_pObject = normal.get();
    first.get()->usFrustumCull = 0x1ff; // full word matters
    second.get()->spLight.m_pObject = normal.get();

    LightingPropertyNode nodes[] = {
        {nullptr, nullptr, detached.get()}, {nullptr, nullptr, disabled.get()},
        {nullptr, nullptr, casting.get()}, {nullptr, nullptr, first.get()},
        {nullptr, nullptr, second.get()},
    };
    for (unsigned i = 1; i < sizeof(nodes) / sizeof(nodes[0]); ++i)
    {
        nodes[i-1].m_pkNext = &nodes[i];
        nodes[i].m_pkPrev = &nodes[i-1];
    }
    auto check = [&](LightingPropertyNode* head, ShadowSceneLight* expected,
                     LightingPropertyNode* next, unsigned short count, unsigned short total) {
        property->lLightList.head = head;
        void* cursor = property; // not an input cursor
        assert(property->GetFirstActiveNonShadowLight(cursor) == expected);
        assert(cursor == next);
        assert(property->GetNumberofActiveNonShadowLights() == count);
        assert(property->GetNumberOfActiveLights() == total);
        assert(property->lLightList.head == head);
    };
    check(nullptr, nullptr, nullptr, 0, 0);
    void* all = property;
    void* nonShadow = nullptr;
    assert(!property->GetFirstActiveLight(all) && !all);
    assert(!property->GetNextActiveLight(all) && !all);
    assert(!property->GetNextActiveNonShadowLight(nonShadow) && !nonShadow);
    check(&nodes[4], second.get(), nullptr, 1, 1);
    assert(property->GetFirstActiveLight(all) == second.get() && !all);
    check(nodes, first.get(), &nodes[4], 2, 3);
    // Two independent cursors as used by the 2x pass builder.
    assert(property->GetFirstActiveLight(all) == casting.get() && all == &nodes[3]);
    assert(property->GetFirstActiveNonShadowLight(nonShadow) == first.get() && nonShadow == &nodes[4]);
    assert(property->GetNextActiveLight(all) == first.get() && all == &nodes[4]);
    assert(property->GetNextActiveNonShadowLight(nonShadow) == second.get() && !nonShadow);
    assert(property->GetNextActiveLight(all) == second.get() && !all);
    assert(!property->GetNextActiveNonShadowLight(nonShadow) && !nonShadow);
    assert(!property->GetNextActiveLight(all) && !all);

    nodes[2].m_pkNext = nullptr;
    check(nodes, nullptr, nullptr, 0, 1);
    all = nonShadow = nodes;
    assert(property->GetNextActiveLight(all) == casting.get() && !all);
    assert(!property->GetNextActiveNonShadowLight(nonShadow) && !nonShadow);
    nodes[2].m_pkNext = &nodes[3];
    nodes[3].m_element = nullptr;
    check(nodes, nullptr, &nodes[4], 1, 2);
    check(&nodes[3], nullptr, &nodes[4], 1, 1);
    assert(!property->GetFirstActiveLight(all) && all == &nodes[4]);
    all = &nodes[3];
    nonShadow = nodes;
    assert(!property->GetNextActiveLight(all) && all == &nodes[4]);
    assert(!property->GetNextActiveNonShadowLight(nonShadow) && nonShadow == &nodes[4]);
    assert(property->GetNextActiveLight(all) == second.get() && !all);
    assert(property->GetNextActiveNonShadowLight(nonShadow) == second.get() && !nonShadow);
    // The first query excludes byte 1; the count admits only byte 0.
    const unsigned char raw = 2;
    std::memcpy(&casting.get()->bCastShadow, &raw, sizeof(raw));
    check(nodes, casting.get(), &nodes[3], 1, 2);
    nonShadow = nodes;
    assert(property->GetNextActiveNonShadowLight(nonShadow) == casting.get() && nonShadow == &nodes[3]);
    std::puts("Win32 active and non-shadow light first/next, counts, flags and cursors passed");
}
