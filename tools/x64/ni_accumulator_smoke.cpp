// Exercise the actual generated x86 base objects. Only visible geometry,
// renderer callbacks and a deliberately colliding clone map are test fixtures.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Requires Win32 and enabled assertions
#endif
#include <cassert>
#include <cstdio>
#include <type_traits>
#include <cstdint>
#include <cstring>
#include <new>
#include <algorithm>
#include <climits>
#include "fnv_x64.h"
#include "NiStream.h"
#include "fnv_native_nirtti.inl"
#include "fnv_native_nirefobject.inl"
#include "fnv_native_nistream_group.inl"
#include "fnv_native_niobject.inl"
#include "fnv_native_pointer_pool.inl"
#include "niviewerstrings.cpp"
#include "nibound.cpp"
#include "niaccumulator.cpp"
#include "nibacktofrontaccumulator.cpp"
#include "world_bounds.inl"
#include "alpha_bodies.inl"
#include "skin_rtti.inl"
#include "NiCloningProcess.h"
#include "NiTimeController.h"
#include "NiExtraData.h"
#include "fnv_native_string_table.inl"
#include "clone_bodies.inl"

NiRenderer* NiRenderer::ms_pRenderer;
static_assert(std::is_abstract<NiAccumulator>::value, "slot 37 is pure on the PC base");

class NiVisibleArray {
public:
    NiGeometry** items;
    unsigned count;
};

#include "ni_clone_maps_smoke.inl"

static void CheckClone()
{
    NiAlphaAccumulator source;
    NiBackToFrontAccumulator other;
    TestContext context;
    auto& clones = *context.m_pCloneMap;
    auto& processed = *context.m_pProcessMap;
    source.m_bInterfaceSort = source.m_bSortByClosestPoint = true;
    source.m_bObserveNoSortHint = false;
    auto* first = static_cast<NiAlphaAccumulator*>(source.MakeClone(context));
    assert(first != &source && first->IsEqual(&source) && !first->IsEqual(&other));
    assert(!first->m_bObserveNoSortHint && first->m_bSortByClosestPoint && !first->m_bInterfaceSort);
    assert(clones.m_kItemCount.m_uiCount == 1 && clones.m_ppkHashTable[0]->m_val == first);
    assert(!processed.m_kItemCount.m_uiCount);
    auto* second = other.MakeClone(context);
    assert(second->GetRTTI() == &NiBackToFrontAccumulator::ms_kRTTI);
    auto* replacement = source.MakeClone(context);
    assert(clones.m_kItemCount.m_uiCount == 2);
    auto* node = clones.m_ppkHashTable[0];
    assert(node->m_key == &other && node->m_val == second);
    assert(node->m_pkNext->m_key == &source && node->m_pkNext->m_val == replacement);
    source.ProcessClone(context);
    source.ProcessClone(context);
    assert(processed.m_kItemCount.m_uiCount == 1);
    assert(processed.m_ppkHashTable[0]->m_key == &source && processed.m_ppkHashTable[0]->m_val);
    assert(node->m_pkNext->m_val == replacement);
    delete first;
    delete second;
    delete replacement;
}

// The geometry and camera records are not constructed or destroyed by
// NiAccumulator. Supply only the PC offsets it reads and a recording slot 55.
template<class T>
struct Record {
    alignas(T) unsigned char bytes[sizeof(T)]{};
    T* get() { return reinterpret_cast<T*>(bytes); }
};

// Only the incoming virtual calls are recorded. The copy operation must
// register the target before recursing and retain the returned objects.
namespace NetClone {
static NiObjectNET* source;
static NiObjectNET* dest;
static NiExtraData* accepted;
static NiExtraData* cloned;
static NiTimeController* controller;
static CloningProcess* context;
static unsigned probes, copies, controls, releases, removals;

static bool __fastcall IsCloneable(NiExtraData* self, void*)
{
    auto* entry = context->m_pCloneMap->m_ppkHashTable[0];
    assert(entry && entry->m_key == source && entry->m_val == dest);
    ++probes;
    return self == accepted;
}
static NiObject* __fastcall MakeClone(NiObject* self, void*, CloningProcess& process)
{
    assert(&process == context);
    if (self == accepted) {
        ++copies;
        return cloned;
    }
    assert(self == source->m_spControllers && copies == 1);
    assert(dest->m_usExtraDataSize == 1 && dest->m_ppkExtra[0] == cloned);
    ++controls;
    return controller;
}
static void __fastcall Release(NiRefObject* self, void*)
{
    if (self == cloned) {
        assert(dest->m_usExtraDataSize == 1 && dest->m_ppkExtra[0] == self && !self->m_uiRefCount);
        ++removals;
        return;
    }
    assert(self == dest->m_spControllers && self->m_uiRefCount == 0);
    assert(!controller || !controller->m_uiRefCount);
    ++releases;
}
static void Check()
{
    TestContext process;
    context = &process;
    Record<NiObjectNET> owner, target;
    source = owner.get();
    dest = target.get();
    source->SetName(NiFixedString("Source"));
    dest->SetName(NiFixedString("Target"));
    auto* originalName = source->m_kName.m_kHandle;
    auto* targetName = dest->m_kName.m_kHandle;
    source->CopyMemberData(dest, process);
    assert(dest->m_kName.m_kHandle == targetName && StringRecord(targetName)->refs == 1);
    process.m_eCloneCopyMode = NiObjectNET::COPY_EXACT;
    source->CopyMemberData(dest, process);
    source->CopyMemberData(dest, process);
    assert(dest->m_kName.m_kHandle == originalName && StringRecord(originalName)->refs == 2);
    assert(!StringRecord(targetName)->refs);
    process.m_eCloneCopyMode = NiObjectNET::COPY_UNIQUE;
    process.m_cAppendChar = '!';
    source->CopyMemberData(dest, process);
    auto* unique = dest->m_kName.m_kHandle;
    assert(!strcmp(unique, "Source!") && StringRecord(unique)->refs == 1);
    assert(source->m_kName.m_kHandle == originalName && StringRecord(originalName)->refs == 1);
    source->SetName(NiFixedString());
    source->CopyMemberData(dest, process);
    assert(dest->m_kName.m_kHandle == unique && !StringRecord(originalName)->refs);
    process.m_eCloneCopyMode = NiObjectNET::COPY_EXACT;
    source->CopyMemberData(dest, process);
    assert(!dest->m_kName.m_kHandle && !StringRecord(unique)->refs);
    assert(process.m_pCloneMap->m_kItemCount.m_uiCount == 1);
    assert(process.m_pProcessMap->m_kItemCount.m_uiCount == 0);

    TestContext recurse;
    context = &recurse;
    void* slots[37]{};
    slots[1] = reinterpret_cast<void*>(Release);
    slots[18] = reinterpret_cast<void*>(MakeClone);
    slots[36] = reinterpret_cast<void*>(IsCloneable);
    Record<NiExtraData> rejected, allowed, extra;
    accepted = allowed.get();
    cloned = extra.get();
    cloned->SetName(NiFixedString("Clone"));
    NiExtraData* list[] = {nullptr, rejected.get(), accepted};
    source->m_ppkExtra = list;
    source->m_usExtraDataSize = 3;
    *reinterpret_cast<void***>(accepted) = slots;
    *reinterpret_cast<void***>(rejected.get()) = slots;
    *reinterpret_cast<void***>(cloned) = slots;
    Record<NiTimeController> input, previous, replacement;
    source->m_spControllers = input.get();
    dest->m_spControllers = previous.get();
    controller = replacement.get();
    *reinterpret_cast<void***>(input.get()) = slots;
    *reinterpret_cast<void***>(previous.get()) = slots;
    *reinterpret_cast<void***>(controller) = slots;
    previous.get()->m_uiRefCount = 1;
    source->CopyMemberData(dest, recurse);
    assert(probes == 2 && copies == 1 && controls == 1 && releases == 1);
    assert(cloned->m_uiRefCount == 1 && !accepted->m_uiRefCount);
    assert(dest->m_spControllers == controller && controller->m_uiRefCount == 1);
    source->m_usExtraDataSize = 0;
    source->CopyMemberData(dest, recurse);
    assert(controls == 2 && releases == 1 && controller->m_uiRefCount == 1);
    source->m_spControllers = nullptr;
    source->CopyMemberData(dest, recurse);
    assert(controls == 2 && releases == 1 && dest->m_spControllers == controller);
    source->m_spControllers = input.get();
    controller = nullptr;
    source->CopyMemberData(dest, recurse);
    assert(controls == 3 && releases == 2 && !dest->m_spControllers);
    assert(!replacement.get()->m_uiRefCount);
    assert(dest->RemoveExtraDataAt(0) && removals == 1);
    assert(dest->m_usExtraDataSize == 0 && !dest->m_ppkExtra[0]);
    assert(!dest->RemoveExtraDataAt(0) && removals == 1);
    _NiFree_00aa10f0(dest->m_ppkExtra);
    cloned->SetName(NiFixedString());
    NiGlobalStringTable_FreeUnusedStrings();
}
}

static NiGeometry* calls[12];
static unsigned count;
static void __fastcall Render(NiGeometry* item, void*, NiRenderer* renderer)
{
    assert(renderer == NiRenderer::ms_pRenderer && count < 12);
    calls[count++] = item;
}

static void CheckLifecycle()
{
    Record<NiRenderer> renderer;
    Record<NiGeometry> geom[3];
    Record<NiCamera> view;
    Record<NiAlphaProperty> properties[3];
    NiBound bounds[2];
    void* slots[56]{};
    slots[55] = reinterpret_cast<void*>(Render);
    NiGeometry* items[] = {geom[0].get(), geom[1].get(), geom[2].get()};
    NiVisibleArray visible{items, 3};
    for (unsigned i = 0; i < 3; ++i)
    {
        *reinterpret_cast<void***>(items[i]) = slots;
        items[i]->m_PropertyState.m_aspProps[0] = properties[i].get();
        properties[i].get()->m_uFlags = 1;
    }
    NiRenderer::ms_pRenderer = renderer.get();
    view.get()->m_kWorld.m_Rotate.m_pEntry[1][0] = 1.f;
    view.get()->m_kWorld.m_Translate.x = -100.f;
    bounds[0].m_kCenter.y = 10.f;
    bounds[1].m_kCenter.y = 4.f;
    bounds[0].m_kCenter.x = bounds[0].m_kCenter.z = bounds[1].m_kCenter.x = bounds[1].m_kCenter.z = 0.f;
    bounds[0].m_fRadius = 20.f;
    bounds[1].m_fRadius = 1.f;
    items[0]->m_kWorldBound = reinterpret_cast<FourComponentFloatVector*>(&bounds[0]);
    items[1]->m_kWorldBound = reinterpret_cast<FourComponentFloatVector*>(&bounds[1]);
    for (unsigned i = 0; i < 3; ++i)
    {
        NiAVObject& object = *items[i];
        const NiAVObject& viewObject = object;
        NiBound& expected = i == 2 ? DAT_011f4288 : bounds[i];
        assert(&object.GetBoundingVolume() == &expected);
        assert(&viewObject.GetBoundingVolume() == &expected);
        assert(&viewObject.NiAVObject_GetWorldBound() == &expected);
        assert(&object.GetBoundingVolume().GetNavMeshData() == &expected.m_kCenter);
        assert(&viewObject.GetBoundingVolume().GetNavMeshData() == &expected.m_kCenter);
    }
    assert(!items[2]->m_kWorldBound);
    items[0]->m_kWorld.m_Translate.y = 2.f;
    items[1]->m_kWorld.m_Translate.y = -5.f;
    items[2]->m_kWorld.m_Translate.y = 8.f;

    NiBackToFrontAccumulator back;
    NiAccumulator* base = &back;
    assert(!base->RegisterObject(items[0]) && base->AddShared(nullptr));
    base->ClearSharedMap();
    base->StartAccumulating(view.get());
    base->RegisterObjectArray(&visible);
    count = 0;
    base->FinishAccumulating();
    assert(count == 3 && calls[0] == items[0] && calls[1] == items[1] && calls[2] == items[2]);
    assert(!back.m_pkCamera && !back.m_kItems.m_pkHead && !back.m_kItems.m_pkTail);

    auto* alpha = new NiAlphaAccumulator;
    base = alpha;
    assert(alpha->GetRTTI() == &NiAlphaAccumulator::ms_kRTTI);
    assert(!alpha->m_pkCamera && !alpha->m_kItemsToSortAndRender);
    assert(!alpha->m_iNumItems && !alpha->m_iMaxItems && !alpha->m_ppkItems && !alpha->m_pfDepths);
    assert(!alpha->m_kItems.m_kItemCount.m_uiCount && !alpha->m_kItems.m_pkHead && !alpha->m_kItems.m_pkTail);
    assert(alpha->m_bObserveNoSortHint && !alpha->m_bSortByClosestPoint && !alpha->m_bInterfaceSort);
    properties[0].get()->m_uFlags = 0;
    properties[1].get()->m_uFlags = 0x2001;
    items[2]->m_uFlags = 0x40;
    count = 0;
    base->RegisterObjectArray(&visible);
    assert(count == 3 && calls[0] == items[0] && calls[1] == items[1] && calls[2] == items[2]);
    alpha->m_bObserveNoSortHint = false;
    properties[0].get()->m_uFlags = 1;
    items[2]->m_uFlags = 0;
    base->StartAccumulating(view.get());
    for (auto* item : items)
        assert(base->RegisterObject(item));
    assert(alpha->m_kItems.m_kItemCount.m_uiCount == 3);
    assert(alpha->m_kItems.m_pkHead->m_element == items[0] && alpha->m_kItems.m_pkTail->m_element == items[2]);
    NiRenderer::ms_pRenderer = nullptr;
    base->FinishAccumulating();
    assert(alpha->m_pkCamera == view.get() && alpha->m_kItems.m_kItemCount.m_uiCount == 3);
    NiRenderer::ms_pRenderer = renderer.get();
    count = 0;
    alpha->m_bSortByClosestPoint = true;
    base->FinishAccumulating();
    assert(count == 3 && calls[0] == items[1] && calls[1] == items[2] && calls[2] == items[0]);
    assert(!alpha->m_pkCamera && alpha->m_iCurrItem == 0);
    count = 0;
    alpha->m_bInterfaceSort = true;
    base->StartAccumulating(view.get());
    base->RegisterObjectArray(&visible);
    base->FinishAccumulating();
    assert(count == 3 && calls[0] == items[2] && calls[1] == items[0] && calls[2] == items[1]);

    // Leave queued entries and prior scratch arrays live through virtual delete.
    base->RegisterObjectArray(&visible);
    auto* head = alpha->m_kItems.m_pkHead;
    auto* middle = head->m_pkNext;
    auto* tail = alpha->m_kItems.m_pkTail;
    auto* sorted = alpha->m_ppkItems;
    auto* depths = alpha->m_pfDepths;
    assert(FnvMemory::Size(sorted) >= 12 && FnvMemory::Size(depths) >= 12);
    delete base;
    assert(!FnvMemory::Size(sorted) && !FnvMemory::Size(depths));
    NiTPointerAllocator<unsigned> pool;
    assert(pool.Allocate() == tail && pool.Allocate() == middle && pool.Allocate() == head);
    pool.Deallocate(head);
    pool.Deallocate(middle);
    pool.Deallocate(tail);
    NiRenderer::ms_pRenderer = nullptr;
}

int main()
{
    const auto objects = NiRefObject::ms_lObjectCount;
    Record<BSDismemberSkinInstance> skin;
    // Call the two PC getters directly; no renderer or skin mesh is constructed.
    auto* base = skin.get()->NiSkinInstance::GetRTTI();
    auto* dismember = skin.get()->BSDismemberSkinInstance::GetRTTI();
    assert(base == &NiSkinInstance::ms_kRTTI && !strcmp(base->m_pcName, "NiSkinInstance"));
    assert(dismember == &BSDismemberSkinInstance::ms_kRTTI && !strcmp(dismember->m_pcName, "BSDismemberSkinInstance"));
    assert(base != dismember && base->m_pkBaseRTTI == &NiObject::ms_RTTI && dismember->m_pkBaseRTTI == &NiObject::ms_RTTI);
    std::puts("NiSkinInstance Win32: both exact descriptor identities, names and PC parents passed");
    CheckClone();
    NetClone::Check();
    std::puts("NiObjectNET Win32: clone registration, three name modes, extra filtering and controller lifetimes passed");
    assert(NiRefObject::ms_lObjectCount == objects);
    for (int i = 0; i < 3; ++i)
    {
        CheckLifecycle();
        assert(NiRefObject::ms_lObjectCount == objects);
    }
    std::puts("NiAccumulator Win32: clone maps, base virtual slots, alpha flags, three sort modes, node return and cleanup passed");
}
