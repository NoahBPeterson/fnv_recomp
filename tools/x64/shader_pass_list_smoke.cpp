// Win32 CPU-side test of the real list, shadow-light filtering and callers.
// The scene images supply passive fields only: no substitute rendering methods.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Build this as Win32 with assertions enabled.
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <windows.h>
#include "NiTListItem.h"
#include "NiCamera.h"
#include "NiLight.h"
#include "NiGeometry.h"
#include "BSShaderAccumulator.h"
#include "BSShaderManager.h"
#include "BSShaderLightingProperty.h"
#include "BSShaderPassLights.h"
#include "TileShaderProperty.h"
#include "ShadowSceneNode.h"
#include "ShadowSceneLight.h"
#include "MemoryManagerGlobals.h"
#include "fnv_native_allocator.h"
#include "fnv_native_nirefobject.inl"
#include "shader_pass_list.inl"

using List = BSShaderProperty::ShaderPassList;
using Entry = BSShaderProperty::ShaderPassEntry;
static_assert(sizeof(Entry) == 0x10 && offsetof(Entry, m_ppShadowSceneLights) == 0xc);
static_assert(sizeof(List) == 0x14 && offsetof(List, m_uiCount) == 0x10);
static_assert(offsetof(List::PassArray, m_pBase) == 4 && offsetof(List::PassArray, m_usESize) == 0xc);

template <class T> struct Image {
    alignas(T) unsigned char bytes[sizeof(T)]{};
    T* get() { return reinterpret_cast<T*>(bytes); }
};

static void checkShaderFlags()
{
    static_assert(offsetof(BSShaderProperty, ulFlags) == 0x20);
    static_assert(offsetof(BSShaderProperty, fAlpha) == 0x28);
    static_assert(offsetof(BSShaderProperty, fFadeAlpha) == 0x2c);
    static_assert(offsetof(BSShaderProperty, iLastRenderPassState) == 0x38);
    static_assert(offsetof(NiGeometry, m_PropertyState) + NiProperty::SHADE * sizeof(void*) == 0xa8);

    Image<BSShaderLightingProperty> lighting;
    Image<NiGeometry> geometry;
    geometry.get()->m_PropertyState.m_aspProps[NiProperty::SHADE] = lighting.get();
    auto* shader = static_cast<BSShaderProperty*>(geometry.get()->m_PropertyState.m_aspProps[NiProperty::SHADE]);
    // Seed by raw PC byte position, independently of the read method's word indexing.
    for (unsigned int bit = 0; bit < 64; ++bit)
    {
        lighting.bytes[0x20 + bit / 8] = static_cast<unsigned char>(1u << (bit % 8));
        for (unsigned int flag = 0; flag < 64; ++flag)
            assert(shader->GetFlag(flag) == (bit == flag));
        lighting.bytes[0x20 + bit / 8] = 0;
        assert(!lighting.get()->GetFlag(bit));

        // Reapplying an already-set or already-clear flag must not evict the pass.
        for (const bool initial : {false, true})
        {
            shader->ulFlags[0] = shader->ulFlags[1] = initial ? 0xffffffffUL : 0UL;
            shader->iLastRenderPassState = 0x313;
            shader->SetFlag(bit, initial);
            assert(shader->iLastRenderPassState == 0x313);
            shader->SetFlag(bit, !initial);
            assert(!shader->iLastRenderPassState);
            for (unsigned int n = 0; n < 64; ++n)
                assert(shader->GetFlag(n) == ((n == bit) != initial));
            shader->iLastRenderPassState = 0x171;
            shader->SetFlag(bit, !initial);
            assert(shader->iLastRenderPassState == 0x171);
        }
        shader->ulFlags[0] = shader->ulFlags[1] = 0;
    }
    // PC 00ba8d00 only changes bit 4 of the low word.
    shader->ulFlags[0] = 0x80000001u;
    shader->ulFlags[1] = 0xf0000010u;
    for (bool enabled : {false, true, true, false, false})
    {
        const bool changed = ((shader->ulFlags[0] & 0x10u) != 0) != enabled;
        shader->iLastRenderPassState = 0x123;
        shader->SetMotionBlurred(enabled);
        assert(shader->iLastRenderPassState == (changed ? 0 : 0x123));
        assert(shader->ulFlags[0] == (enabled ? 0x80000011u : 0x80000001u));
        assert(shader->ulFlags[1] == 0xf0000010u);
    }
}

static void checkGrassSettings()
{
    static_assert(sizeof(Settings383) == 0x20);
    static_assert(offsetof(Owner383, property) == 0xc && offsetof(Owner383, settings) == 0x1c);
    static_assert(offsetof(Settings383, flag400) == 0x1c && offsetof(Settings383, flag1000) == 0x1e);
    Image<BSShaderProperty> shader;
    Owner383 grass{};
    grass.property = shader.get();
    grass.property->ulFlags[0] = 0x80000001u;
    grass.property->ulFlags[1] = 0x80002001u;
    for (unsigned int bits = 0; bits != 8; ++bits)
    {
        Settings383 settings{};
        settings.flag400 = (bits & 1) != 0;
        settings.flag800 = (bits & 2) != 0;
        settings.flag1000 = (bits & 4) != 0;
        grass.property->iLastRenderPassState = 15;
        grass.TallGrassGroup_SetGrassParam(&settings);
        assert(grass.property->ulFlags[0] == 0x80000001u);
        assert(grass.property->ulFlags[1] == (0x80002001u | (bits << 10)));
        assert(grass.property->iLastRenderPassState == (bits == 0 ? 15 : 0));
        grass.property->iLastRenderPassState = 19;
        grass.TallGrassGroup_SetGrassParam(nullptr);
        assert(grass.property->iLastRenderPassState == 19);
    }
}

static void checkPasses()
{
    Image<NiGeometry> geometry, replacement;
    Image<ShadowSceneLight> sun, other, third, fourth;
    Image<SpeedTreeLeafShaderProperty> treeImage;
    Image<BSShaderAccumulator> accumulator;
    Image<ShadowSceneNode> scene;
    Image<NiLight> visible, hidden;
    auto* tree = treeImage.get();
    scene.get()->pSunLight = sun.get();
    accumulator.get()->pActiveShadowSceneNode = scene.get();
    s_activeAccumulator.m_pObject = accumulator.get();

    // Mode 9 returns the separate local-map list before touching the count.
    auto* local = new List(0);
    tree->pLocalMapRenderPassList = local;
    unsigned short count = 0x1234;
    assert(tree->GetRenderPasses(nullptr, 0, &count, 9, nullptr, false) == local);
    assert(count == 0x1234 && !tree->pRenderPassList);
    assert(!local->m_kRenderPasses.m_pBase);

    auto* passes = tree->GetRenderPasses(geometry.get(), 1, &count, 0, nullptr, true);
    auto& array = passes->m_kRenderPasses;
    assert(count == 1 && passes->m_uiCount == 1 && array.m_usGrowBy == 3);
    assert(array.m_usMaxSize == 5 && array.m_usSize == 1 && array.m_usESize == 1);
    Entry* entry = array.m_pBase[0];
    assert(entry->m_usShaderPassType == 0x3e && entry->m_pShaderGeometry == geometry.get());
    assert(entry->m_ucLightCount == 1 && entry->m_ppShadowSceneLights[0] == sun.get());

    hidden.get()->m_uFlags = 1;
    third.get()->spLight.m_pObject = hidden.get();
    other.get()->spLight.m_pObject = visible.get();
    LightingPropertyNode enabled{nullptr, nullptr, other.get()};
    LightingPropertyNode disabled{&enabled, nullptr, third.get()};
    tree->lLightList.head = &disabled;
    // The unchanged key takes the cache path even when given another geometry.
    assert(tree->GetRenderPasses(replacement.get(), 1, &count, 0, nullptr, true) == passes);
    assert(entry->m_pShaderGeometry == geometry.get() && entry->m_ucLightCount == 1);
    tree->bLightListChanged = true;
    entry->m_bRendered = true;
    entry->m_ucLightIndex = entry->m_ucPassIndex = 3;
    assert(tree->GetRenderPasses(replacement.get(), 1, &count, 3, nullptr, true) == passes);
    assert(tree->iLastRenderPassState == 0x301 && passes->m_uiCount == 1 && array.m_pBase[0] == entry);
    assert(entry->m_usShaderPassType == 0x3f && entry->m_pShaderGeometry == replacement.get());
    assert(entry->m_ucLightCount == 2 && entry->m_ucLightCapacity == 2);
    assert(entry->m_ppShadowSceneLights[0] == sun.get() && entry->m_ppShadowSceneLights[1] == other.get());
    assert(!entry->m_bRendered && !entry->m_ucLightIndex && !entry->m_ucPassIndex);

    // Grow once and keep the cached suffix alive until the list is destroyed.
    for (unsigned i = 1; i < 6; ++i)
        passes->Add(geometry.get(), static_cast<unsigned short>(i), false, 4, sun.get(), other.get(), third.get(), fourth.get());
    assert(array.m_usMaxSize == 8 && array.m_usESize == 6 && array.m_usSize == 6);
    auto* last = array.m_pBase[5];
    auto** stored = last->m_ppShadowSceneLights;
    assert(stored[0] == sun.get() && stored[1] == other.get() && stored[2] == third.get() && stored[3] == fourth.get());
    last->FreeLightArray();
    assert(!last->m_ppShadowSceneLights && !FnvMemory::Size(stored));
    last->FreeLightArray();
    last->AllocateLightArray(255);
    stored = last->m_ppShadowSceneLights;
    assert(stored && FnvMemory::Size(stored) >= 255 * sizeof(*stored));
    assert(last->m_ucLightCapacity == 4 && last->m_ucLightCount == 4);
    stored[254] = fourth.get();
    last->m_ucLightCapacity = 255;
    last->BSShaderProperty_RenderPass_SetLights(1, sun.get());
    assert(stored[0] == sun.get() && stored[254] == fourth.get() && last->m_ucLightCount == 1);
    assert(array.m_pBase[0] == entry && !array.m_pBase[6] && !array.m_pBase[7]);
    auto** storage = array.m_pBase;
    auto** firstLights = entry->m_ppShadowSceneLights;
    passes->m_uiCount = 0;
    passes->Add(nullptr, 7, false, 0, nullptr, nullptr, nullptr, nullptr);
    assert(!entry->m_ucLightCount && entry->m_ppShadowSceneLights == firstLights);
    assert(passes->m_uiCount == 1 && array.m_usESize == 6 && FnvMemory::Size(last));
    void** slots[] = {&tree->pDepthMapRenderPassList, &tree->pSIBlockRenderPassList, &tree->pConstAlphaRenderPassList,
                      &tree->pWaterFogRenderPassList, &tree->pSilhouettePassList};
    for (auto slot : slots)
        *slot = new List(1);
    tree->FreeRenderPasses();
    assert(!tree->pRenderPassList && !tree->pLocalMapRenderPassList && !tree->iLastRenderPassState);
    for (auto slot : slots)
        assert(!*slot);
    for (const void* allocation : {static_cast<void*>(passes), static_cast<void*>(local), static_cast<void*>(entry),
                                   static_cast<void*>(last), static_cast<void*>(firstLights), static_cast<void*>(stored),
                                   static_cast<void*>(storage)})
        assert(!FnvMemory::Size(allocation));
    tree->FreeRenderPasses();
    s_activeAccumulator.m_pObject = nullptr;
}

static void checkCachedLights()
{
    Image<BSShaderLightingProperty> lighting;
    Image<NiLight> visible;
    Image<ShadowSceneLight> sun, ordinary, shadow, tail;
    ordinary.get()->spLight.m_pObject = visible.get();
    shadow.get()->spLight.m_pObject = visible.get();
    shadow.get()->bCastShadow = true;
    tail.get()->spLight.m_pObject = visible.get();
    LightingPropertyNode nodes[255]{};
    for (unsigned i = 0; i < 255; ++i)
    {
        nodes[i].m_pkNext = i < 254 ? &nodes[i + 1] : nullptr;
        nodes[i].m_element = tail.get();
    }
    lighting.get()->lLightList.head = nodes;
    List list(4);
    for (unsigned short code : {0x17f, 0x1c3, 0x1c4, 0x1bb})
        list.Add(nullptr, code, true, 1, sun.get(), nullptr, nullptr, nullptr);
    auto** entries = list.m_kRenderPasses.m_pBase;
    auto refresh = [&]() { return RefreshCachedPassLights(*lighting.get(), list, sun.get()); };
    nodes[0].m_element = shadow.get();
    nodes[1].m_element = ordinary.get();
    nodes[2].m_element = nullptr;
    assert(refresh());
    assert(entries[0]->m_ucLightCount == 2 && entries[0]->m_ucLightCapacity == 2);
    auto** slots = entries[0]->m_ppShadowSceneLights;
    assert(slots[0] == sun.get() && slots[1] == ordinary.get());
    assert(entries[1]->m_ppShadowSceneLights[0] == ordinary.get());
    assert(entries[2]->m_ppShadowSceneLights[0] == shadow.get());
    assert(entries[3]->m_ppShadowSceneLights[0] == sun.get());

    nodes[1].m_element = nullptr;
    assert(refresh() && entries[0]->m_ucLightCount == 1 && entries[0]->m_ppShadowSceneLights == slots);
    assert(entries[1]->m_ppShadowSceneLights[0] == sun.get());
    nodes[0].m_element = ordinary.get();
    assert(!refresh()); // first active light no longer casts a shadow

    list.m_uiCount = 1;
    nodes[1].m_element = nodes[2].m_element = tail.get();
    assert(refresh() && !entries[0]->m_ucLightCount && entries[0]->m_ppShadowSceneLights == slots);
    nodes[253].m_pkNext = nullptr;
    assert(refresh() && entries[0]->m_ucLightCount == 255 && entries[0]->m_ucLightCapacity == 255);
    assert(entries[0]->m_ppShadowSceneLights[254] == tail.get());
}

static void checkTile()
{
    Image<TileShaderProperty> tile;
    Image<NiGeometry> geometry;
    auto* property = tile.get();
    auto* list = property->GetRenderPasses(geometry.get(), 7, nullptr, 4, nullptr, false);
    assert(list->m_uiCount == 1 && list->m_kRenderPasses.m_usMaxSize == 1);
    auto* entry = list->m_kRenderPasses.m_pBase[0];
    assert(entry->m_usShaderPassType == 0x42 && entry->m_ucLightIndex == 1 && !entry->m_ucLightCount);
    assert(property->GetRenderPasses(nullptr, 8, nullptr, 5, nullptr, false) == list);
    assert(list->m_uiCount == 1 && entry->m_pShaderGeometry == geometry.get() && property->iLastRenderPassState == 0x407);
    property->FreeRenderPasses();
    assert(!FnvMemory::Size(list) && !FnvMemory::Size(entry));
}

int main()
{
    assert(FnvMemory::Initialize());
    for (int cycle = 0; cycle < 3; ++cycle)
    {
        checkShaderFlags();
        checkGrassSettings();
        checkPasses();
        checkCachedLights();
        checkTile();
    }
    std::puts("Win32 shader passes: 64 flags, tree, tile, cached lights, byte-count boundary, reuse, growth, seven-slot cleanup passed");
}
