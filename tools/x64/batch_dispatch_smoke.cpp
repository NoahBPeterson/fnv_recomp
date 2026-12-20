// Isolated Win32 batch queues: exercise production methods, list nodes,
// map, allocator and state locks. Only the surrounding scene and GPU are fixtures.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Win32 with active checks required
#endif
#include <cassert>
#include <cstddef>
#include <cstdarg>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <new>
#include "BSSimpleList.h"
#include "MemoryManager.h"
#include "NiTListItem.h"
#include "NiTPointerAllocator.h"
#include "bsbatchrenderer_render_state.h"
#include "fnv_native_allocator.h"
#include "fnv_dx9_render_state_bridge.h"
#include "accumulator_callbacks.h"

extern MemoryManager g_memoryManager;
#include "NiUIntMap.inl"
struct NiProperty {};
struct NiAlphaProperty : NiProperty { unsigned short m_uFlags = 0; };
struct NiStencilProperty : NiProperty { unsigned short mode = 0; };
struct NiShadeProperty : NiProperty { int iShaderPropertyType = 0; };
class BSShaderProperty : public NiShadeProperty
{
public:
    class ShaderPassEntry;
    class ShaderPassList;
    unsigned ulFlags[2]{};
    float fAlpha = 1, fFadeAlpha = 1;
    int iLastRenderPassState = 0;
    ShaderPassList* pRenderPassList = nullptr;
};
struct BSShaderLightingProperty : BSShaderProperty { float fForcedDarkness = 0; };
class NiPropertyState { public: NiProperty* m_aspProps[7]{}; };
struct TestBound { struct { float z = 0; } m_kCenter; float m_fRadius = 0; };
struct NiAVObject
{
    NiPropertyState m_PropertyState;
    TestBound world;
    NiProperty* GetProperty(unsigned i) { return m_PropertyState.m_aspProps[i]; }
    const TestBound& GetBoundingVolume() const { return world; }
};
class NiGeometry : public NiAVObject
{
public:
    struct Model { TestBound m_kBound; } model;
    struct { Model* m_pObject; } m_spModelData{&model};
    unsigned immediate = 0;
    void RenderImmediate(struct NiRenderer*);
};
struct ShadowSceneLight {};
struct BSShaderPropertyLightSlot { ShadowSceneLight* light; };
#include "batch_pass_bodies.inl"
static_assert(sizeof(Pass) == 16 && offsetof(Pass, m_bIsBest) == 7, "PC pass");
using PassList = BSShaderProperty::ShaderPassList;
static_assert(sizeof(PassList) == 0x14 && offsetof(PassList, m_uiCount) == 0x10, "PC list");
// Borrowed stack entries in this test are never owned by the shader.
PassList::PassArray::PassArray(unsigned int capacity, unsigned int growBy)
    : m_pBase(nullptr), m_usMaxSize(0), m_usSize(0), m_usESize(0), m_usGrowBy(static_cast<unsigned short>(growBy))
{
    assert(capacity == 0);
}
PassList::PassArray::~PassArray() = default;
void PassList::PassArray::operator delete(void*) noexcept { std::abort(); }
PassList::ShaderPassList(unsigned int capacity) : m_kRenderPasses(capacity, 3), m_uiCount(0) {}
PassList::~ShaderPassList() = default;

struct BSBatchRenderer
{
    void* pRenderPassA = nullptr;
    int iGroupingAlphas = 0;
    bool bAlphaGroupZPrePass = false;
    NiTMap<unsigned, unsigned> RenderPassMap{37};
    unsigned uiRenderPassCount = 32;
    BSSimpleList<unsigned short> kActivePassIndexList;
    virtual void AddPassToGroup(Pass*, unsigned);
    virtual void RenderBatches(unsigned, unsigned, bool);
    void ClearAllGroups(int);
};
class BSShaderAccumulator
{
public:
    bool bWaterReflection = false, bWaterRefraction = false;
    bool bDoDepthPasses = false, bCellHasWater = false, b1stPerson = false;
    bool bRenderDecals = false, bAccumulate = false;
    float iCurrentWaterHeight = 0;
    unsigned uiBatchRendererCount = 2;
    BSBatchRenderer* pBatchRenderer[2]{};
    int eRenderMode = 23;
};
thread_local unsigned BSBatchRendererIndex;
static int DAT_011f91d8 = 0x6000002f;
static BSShaderAccumulator accumulator;
static bool DAT_011f9421 = true, DAT_011f94a6 = true;
static unsigned invalidations, finishes;
struct Lighting30Shader { static void InvalidateShaderConstants() { ++invalidations; } };
void BSBatchRenderer_EndPass() { ++finishes; }

namespace FnvStartup {
class DX9RenderState
{
public:
    unsigned cull = 0;
    bool alpha = false, coverage = false;
    unsigned coverageChanges = 0;
    void SetState(unsigned id, unsigned value, bool save, bool lock)
    {
        assert(!save && !lock);
        if (id == 15)
            alpha = value != 0;
        else
        {
            assert(id == 0xb5 && (value == 0x434f5441 || value == 0));
            coverage = value != 0;
            ++coverageChanges;
        }
    }
};
void SetCullMode(DX9RenderState* state, unsigned mode) noexcept { state->cull = mode; }
}
struct NiRenderer { static NiRenderer* ms_pRenderer; };
static FnvStartup::DX9RenderState device;
struct NiDX9Renderer : NiRenderer
{
    unsigned char prefix[0x8b8]{};
    FnvStartup::DX9RenderState* pRenderState = &device;
};
static NiDX9Renderer renderer;
NiRenderer* DAT_011f9508 = &renderer;
NiRenderer* NiRenderer::ms_pRenderer = &renderer;

struct Draw
{
    Pass* pass;
    unsigned id, cull;
    bool test, alphaPass, geometryStates, coverage;
};
static Draw draws[64];
static unsigned drawCount;
void BSBatchRenderer_RenderPassImmediately(Pass* pass, unsigned id, bool test, bool alphaPass, bool geometryStates)
{
    assert(drawCount < 64);
    draws[drawCount++] = {pass, id, device.cull, test, alphaPass, geometryStates, device.coverage};
    if (!geometryStates)
        assert(device.alpha == test);
}

// Record just the GPU-facing operations beyond the six callbacks.
class NiShader {};
struct ConstantRecorder { unsigned runs = 0; void ResetShaderConstantMap() { ++runs; } };
struct NiD3DShader : NiShader
{
    ConstantRecorder vertex, pixel;
    struct { ConstantRecorder* m_pObject; } m_spVertexConstantMap{&vertex}, m_spPixelConstantMap{&pixel};
};
struct BSShader : NiD3DShader { unsigned iShaderType = 0; };
static BSShader effect;
struct BSShaderManager
{
    static BSShaderAccumulator* GetAccumulator() { return &accumulator; }
    static NiShader* GetShader(unsigned id) { assert(id == 1); return &effect; }
};
static Pass* DAT_011f91e0;
static unsigned DAT_011f91e4;
static bool DAT_011f91a7;
static float DAT_011fa0d0, DAT_011a9bd0 = 0.375f;
static unsigned resets, enabled, lightCount;
static float darkness;
struct FUN_00b71360_water;
static FUN_00b71360_water* recordedLights[2];
void ResetColorSlots(int slot) { assert(slot == 0); ++resets; }
void ShadowLightShader_EnableConstantsForPass(unsigned id) { enabled = id; }
void BSShaderLightingProperty_SetLight(unsigned index, FUN_00b71360_water* light, float value)
{
    assert(index == lightCount && index < 2);
    recordedLights[lightCount++] = light;
    darkness = value;
}
void NiGeometry::RenderImmediate(NiRenderer* target)
{
    assert(target == &renderer && DAT_011f91e0->m_pShaderGeometry == this);
    ++immediate;
}

#include "batch_dispatch_bodies.inl"

static void CheckMap()
{
    using Map = NiTMap<unsigned, unsigned>;
    static_assert(sizeof(Map) == 0x10 && offsetof(Map, m_kItemCount) == 0xc, "Win32 batch map");
    static_assert(sizeof(Map::EntryType) == 12, "PC unsigned map item");
    void* buckets;
    void* entries[4]{};
    {
        Map map(37);
        assert(map.m_uiHashSize == 37 && !map.m_kItemCount.m_uiCount);
        buckets = map.m_ppkHashTable;
        assert(FnvMemory::Size(buckets) >= 37 * sizeof(void*));
        for (unsigned i = 0; i < 37; ++i)
            assert(!map.m_ppkHashTable[i]);
        unsigned value = 0xbadbeef;
        assert(!map.GetAt(1, value) && value == 0xbadbeef);
        map.SetAt(1, 10);
        map.SetAt(38, 20);
        map.SetAt(75, 30);
        map.SetAt(0, 0);
        assert(map.m_kItemCount.m_uiCount == 4);
        auto* head = map.m_ppkHashTable[1];
        auto* cursor = head;
        unsigned n = 0;
        for (unsigned key : {75u, 38u, 1u})
        {
            assert(cursor && cursor->m_key == key);
            entries[n++] = cursor;
            cursor = cursor->m_pkNext;
        }
        assert(!cursor);
        entries[3] = map.m_ppkHashTable[0];
        for (auto* address : entries)
            assert(FnvMemory::Size(address) >= sizeof(Map::EntryType));
        map.SetAt(38, 42);
        assert(map.m_kItemCount.m_uiCount == 4 && map.m_ppkHashTable[1] == head);
        assert(map.GetAt(1, value) && value == 10);
        assert(map.GetAt(38, value) && value == 42);
        assert(map.GetAt(75, value) && value == 30);
        assert(!map.GetAt(112, value) && value == 30);
        assert(map.GetAt(0, value) && !value);
        void* iter = map.GetFirstPos();
        for (unsigned expected : {0u, 75u, 38u, 1u})
        {
            unsigned key, found;
            assert(iter);
            map.GetNext(iter, key, found);
            assert(key == expected && map.GetAt(key, value) && found == value);
        }
        assert(!iter);
        assert(!map.RemoveAt(112) && map.m_kItemCount.m_uiCount == 4);
        assert(map.RemoveAt(38) && !map.GetAt(38, value));
        assert(map.GetAt(75, value) && value == 30);
        assert(map.GetAt(1, value) && value == 10);
        assert(!FnvMemory::Size(entries[1]) && map.m_kItemCount.m_uiCount == 3);
        assert(map.RemoveAt(75) && map.m_ppkHashTable[1] == entries[2]);
        assert(map.RemoveAt(1) && !map.m_ppkHashTable[1]);
        map.RemoveAll();
        assert(!map.GetFirstPos() && !map.m_kItemCount.m_uiCount);
        map.SetAt(38, 7);
        assert(map.GetAt(38, value) && value == 7);
        entries[1] = map.m_ppkHashTable[1];
    }
    for (auto* address : entries)
        assert(!FnvMemory::Size(address));
    assert(!FnvMemory::Size(buckets));
}

struct PropertyRecorder final : RegistrationProperty
{
    NiGeometry* owner = nullptr;
    PassList* passes = nullptr;
    PassList* extras = nullptr;
    Pass* depth = nullptr;
    unsigned builds = 0, entryQueries = 0;
    bool switchToImmediate = false;
    void Slot37() override { assert(false); }
    void Slot38() override { assert(false); }
    void Slot39() override { assert(false); }
    void Slot41() override { assert(false); }
    void Slot44() override { assert(false); }
    void Slot45() override { assert(false); }
    ShaderPassList* CreateRenderPasses(NiGeometry* geom, unsigned flags, unsigned short* count,
                                       unsigned mode, BSShaderAccumulator* accum, bool first) override
    {
        assert(geom == owner && flags == 0x6000002f && *count == 0 && first);
        assert(mode == 23 && accum == &accumulator);
        ++builds;
        return passes;
    }
    ShaderPassList* GetExtraCommands() override
    {
        if (switchToImmediate)
            accumulator.bAccumulate = false;
        return extras;
    }
    ShaderPassEntry* GetCommand(NiGeometry* geom) override { assert(owner == geom); return depth; }
    ShaderPassList* GetEntries(NiGeometry* geom) override
    {
        assert(owner == geom);
        ++entryQueries;
        return passes;
    }
};

struct BatchRecorder final : BSBatchRenderer
{
    unsigned count = 0, id = 0;
    Pass* last = nullptr;
    void AddPassToGroup(Pass* pass, unsigned key) override
    {
        last = pass;
        id = key;
        ++count;
    }
};
static int lastSlot, lastSide, lastFlag;
static unsigned dispatches;
static Pass* dispatched;
void RSGroup::DispatchToSlot(RSCommand* command, int slot, int flag)
{
    assert(reinterpret_cast<BSBatchRenderer*>(this) == accumulator.pBatchRenderer[BSBatchRendererIndex]);
    dispatched = reinterpret_cast<Pass*>(command);
    lastSlot = slot;
    lastFlag = flag;
    ++dispatches;
}
void RSGroup::SetupStage(RSCommand* command, int side)
{
    assert(reinterpret_cast<BSBatchRenderer*>(this) == accumulator.pBatchRenderer[BSBatchRendererIndex]);
    dispatched = reinterpret_cast<Pass*>(command);
    lastSide = side;
}

static void CheckSubmission()
{
    BSBatchRenderer left, right;
    PassGroup_Layout group;
    right.pRenderPassA = &group;
    right.uiRenderPassCount = 1;
    accumulator.pBatchRenderer[0] = &left;
    accumulator.pBatchRenderer[1] = &right;
    BSBatchRendererIndex = 1;
    NiGeometry geom{};
    BSShaderProperty shader;
    geom.m_PropertyState.m_aspProps[3] = &shader;
    Pass skip{&geom, 0, false, 0, nullptr}, pass{&geom, 0x231, false, 0, nullptr};
    Pass* items[]{&skip, &pass};
    PassList list(0);
    list.m_uiCount = 2;
    list.m_kRenderPasses.m_pBase = items;
    PropertyRecorder source{};
    source.owner = &geom;
    RegisterShaderObject* submit = AccumulateRenderPasses;
    assert(submit(&accumulator, &geom, &geom.m_PropertyState, &source, &effect));
    assert(!group.ItemUpdateArray);
    source.passes = &list;
    assert(submit(&accumulator, &geom, &geom.m_PropertyState, &source, &effect));
    assert(!left.RenderPassMap.m_kItemCount.m_uiCount && right.RenderPassMap.m_kItemCount.m_uiCount == 1);
    assert(right.kActivePassIndexList.m_item == 0x231 && group.ItemUpdateArray == 1);
    assert(static_cast<BatchPassNode*>(group.kPassLists[0].pHead)->m_element == &pass);
    BSBatchRendererIndex = 0;
    accumulator = {};
}

static void CheckRegistration()
{
    BatchRecorder batch;
    accumulator = {};
    accumulator.pBatchRenderer[0] = &batch;
    NiGeometry geom{};
    PropertyRecorder property;
    property.owner = &geom;
    Pass ordinary{&geom, 0x231, false, 0, nullptr}, depth{&geom, 0x232, true, 0, nullptr};
    Pass* entries[]{&ordinary};
    PassList list(0), cached(0);
    list.m_uiCount = 1;
    list.m_kRenderPasses.m_pBase = entries;
    property.passes = &list;
    property.pRenderPassList = &cached;
    auto invoke = [&](RegisterShaderObject* callback) {
        assert(callback(&accumulator, &geom, &geom.m_PropertyState, &property, &effect));
    };

    invoke(ThisCall_Ret1);
    invoke(AddEntriesToAccumulator);
    assert(!property.entryQueries && !property.builds && !batch.count);
    accumulator.bWaterRefraction = true;
    ordinary.m_usShaderPassType = 0;
    invoke(AddEntriesToAccumulator);
    assert(property.entryQueries == 1 && batch.count == 1 && !batch.id && batch.last == &ordinary);
    ordinary.m_usShaderPassType = 0x231;
    accumulator.bWaterRefraction = false;

    effect.iShaderType = 22;
    invoke(BSShaderAccumulator_RegisterObject_ConstAlpha);
    effect.iShaderType = 13;
    accumulator.bWaterReflection = true;
    invoke(ProcessCommands);
    accumulator.bWaterReflection = false;
    geom.model.m_kBound.m_fRadius = 50;
    invoke(Object_ProcessAndReturnValue_00b64440);
    property.ulFlags[1] = 0x40000;
    geom.model.m_kBound.m_fRadius = 49;
    invoke(Object_ProcessAndReturnValue_00b64440);
    assert(!property.builds && batch.count == 1);
    geom.model.m_kBound.m_fRadius = 50;
    effect.iShaderType = 22;
    invoke(Object_ProcessAndReturnValue_00b64440);
    assert(!property.builds);
    effect.iShaderType = 0;
    invoke(Object_ProcessAndReturnValue_00b64440);
    assert(property.builds == 1 && batch.count == 2 && batch.id == 0x231);
    invoke(BSShaderAccumulator_RegisterObject_ConstAlpha);
    assert(property.builds == 2 && batch.count == 3);

    // Changing grouping invalidates cached passes; a second identical build must not.
    batch.iGroupingAlphas = 1;
    batch.bAlphaGroupZPrePass = true;
    property.iLastRenderPassState = 19;
    cached.m_uiCount = 4;
    accumulator.bDoDepthPasses = true;
    property.depth = &depth;
    invoke(ProcessCommands);
    assert(lastSlot == 11 && !lastFlag && dispatched == &depth);
    assert(!cached.m_uiCount && !property.iLastRenderPassState && (property.ulFlags[0] & 0x200));
    property.iLastRenderPassState = 9;
    cached.m_uiCount = 3;
    invoke(ProcessCommands);
    assert(cached.m_uiCount == 3 && property.iLastRenderPassState == 9);
    accumulator.b1stPerson = true;
    invoke(ProcessCommands);
    assert(lastSlot == 12 && !lastFlag && dispatched == &depth);
    assert(property.ulFlags[1] == 0x40040 && !property.iLastRenderPassState && cached.m_uiCount == 3);
    accumulator.bDoDepthPasses = false;
    accumulator.b1stPerson = false;
    batch.iGroupingAlphas = 0;
    ordinary.m_ucLightIndex = 1;
    accumulator.bCellHasWater = true;
    geom.world.m_kCenter.z = -1;
    invoke(ProcessCommands);
    assert(lastSide == 1 && dispatched == &ordinary);
    assert(!cached.m_uiCount && !(property.ulFlags[0] & 0x200) && property.ulFlags[1] == 0x40000);
    geom.world.m_kCenter.z = 0;
    invoke(ProcessCommands);
    assert(lastSide == 0);
    geom.world.m_kCenter.z = -1;
    accumulator.bCellHasWater = false;
    invoke(ProcessCommands);
    assert(lastSide == 0);

    const auto queued = batch.count;
    for (bool decals : {false, true})
    {
        accumulator.bRenderDecals = decals;
        constexpr int slots[]{-1,-1,10,1,2,3,6,8,-1,-1,0,-1,-1,-1,9};
        for (unsigned i = 2; i <= 14; ++i)
        {
            ordinary.m_ucLightIndex = static_cast<unsigned char>(i);
            const auto count = dispatches;
            invoke(ProcessCommands);
            if (slots[i] < 0 || (!decals && (i == 4 || i == 5)))
                assert(count == dispatches);
            else
                assert(dispatches == count + 1 && lastSlot == slots[i] && lastFlag == (i == 4) && dispatched == &ordinary);
        }
    }
    assert(batch.count == queued);

    // The extra list is queried only for first person. Re-check accumulation per
    // extra, including a transition to immediate drawing in GetExtraCommands.
    ordinary.m_ucLightIndex = 8;
    PassList extras(0);
    Pass* extraPasses[]{&depth};
    extras.m_uiCount = 1;
    extras.m_kRenderPasses.m_pBase = extraPasses;
    property.extras = &extras;
    accumulator.bAccumulate = true;
    invoke(ProcessCommands);
    assert(batch.count == queued);
    accumulator.b1stPerson = true;
    invoke(ProcessCommands);
    assert(batch.count == queued + 1 && !batch.id && batch.last == &depth && !geom.immediate);
    BSShaderLightingProperty lighting;
    lighting.iShaderPropertyType = 12;
    lighting.fForcedDarkness = 0.125f;
    geom.m_PropertyState.m_aspProps[3] = &lighting;
    ShadowSceneLight lights[2];
    ShadowSceneLight* pointers[]{&lights[0], &lights[1]};
    depth.m_ucLightCount = 2;
    depth.m_ppShadowSceneLights = pointers;
    DAT_011f94a6 = DAT_011f91a7 = true;
    const auto previous = invalidations;
    property.switchToImmediate = true;
    invoke(ProcessCommands);
    assert(effect.vertex.runs == 1 && effect.pixel.runs == 1 && enabled == depth.m_usShaderPassType);
    assert(DAT_011f91e0 == &depth && DAT_011f91e4 == enabled && invalidations == previous + 1);
    assert(geom.immediate == 1 && resets == 1 && lightCount == 2 && darkness == lighting.fForcedDarkness);
    assert(DAT_011fa0d0 == DAT_011a9bd0);
    for (unsigned i = 0; i < lightCount; ++i)
        assert(reinterpret_cast<ShadowSceneLight*>(recordedLights[i]) == pointers[i]);

    depth.m_ucLightCount = 0;
    DAT_011f94a6 = false;
    lighting.iShaderPropertyType = 1;
    for (auto id : {0x10u, 0x13u, 0x1c8u, 0x1cbu})
        BSShaderAccumulator_RenderPassImmediately(&depth, id);
    assert(geom.immediate == 5 && resets == 1 && invalidations == previous + 1);
    for (auto id : {0x0fu, 0x14u, 0x1c7u, 0x1ccu})
        BSShaderAccumulator_RenderPassImmediately(&depth, id);
    assert(geom.immediate == 9 && resets == 5);
    lighting.iShaderPropertyType = 13;
    BSShaderAccumulator_RenderPassImmediately(&depth, 0x14);
    geom.m_PropertyState.m_aspProps[3] = nullptr;
    BSShaderAccumulator_RenderPassImmediately(&depth, 0x14);
    assert(geom.immediate == 11 && resets == 5);
    DAT_011f91e0 = nullptr;
    accumulator = {};
}

static void CheckList(const BSBatchRenderer__PassList& list, std::initializer_list<Pass*> expected)
{
    assert(list.Allocator.ItemUpdateArray == expected.size());
    auto* node = static_cast<BatchPassNode*>(list.pHead);
    BatchPassNode* prev = nullptr;
    for (auto* p : expected)
    {
        assert(node && node->m_element == p && node->m_pkPrev == prev);
        prev = node;
        node = node->m_pkNext;
    }
    assert(!node && list.pTail == prev);
}

static void CheckDispatch()
{
    BSBatchRenderer batch;
    auto* groups = new PassGroup_Layout[batch.uiRenderPassCount];
    batch.pRenderPassA = groups;
    NiGeometry geom{};
    NiAlphaProperty alpha;
    NiStencilProperty stencil;
    BSShaderProperty shader;
    auto& props = geom.m_PropertyState.m_aspProps;
    props[0] = &alpha;
    props[3] = &shader;
    props[4] = &stencil;
    auto submit = [&](Pass& pass) { batch.AddPassToGroup(&pass, pass.m_usShaderPassType); };

    Pass nullGeometry{nullptr, 0, false, 0, nullptr};
    batch.AddPassToGroup(nullptr, 9);
    batch.AddPassToGroup(&nullGeometry, 9);
    assert(!batch.RenderPassMap.m_kItemCount.m_uiCount);

    Pass q[] = {
        {&geom, 50, false, 0, nullptr}, {&geom, 50, false, 0, nullptr},
        {&geom, 50, true, 0, nullptr}, {&geom, 50, true, 0, nullptr}, {&geom, 50, true, 0, nullptr}
    };
    for (int i = 0; i < 5; ++i)
    {
        alpha.m_uFlags = i >= 2 ? 0x200 : 0;
        stencil.mode = i == 1 || i == 2 ? 0xc00 : 0;
        shader.ulFlags[1] = i == 4 ? 0x400000 : 0;
        submit(q[i]);
        CheckList(groups[0].kPassLists[i], {&q[i]});
    }
    assert(groups[0].ItemUpdateArray == 5 && !batch.kActivePassIndexList.m_pkNext);
    shader.ulFlags[1] = 0;
    // 13, 50 and 87 collide in the 37-bucket map, but their draw groups must not.
    Pass tail{&geom, 87, false, 0, nullptr}, head{&geom, 13, false, 0, nullptr}, middle{&geom, 30, false, 0, nullptr};
    submit(tail);
    submit(head);
    submit(middle);
    auto* active = &batch.kActivePassIndexList;
    for (auto id : {13, 30, 50, 87})
    {
        assert(active && active->m_item == id);
        active = active->m_pkNext;
    }
    assert(!active);

    auto* firstNode = groups[0].kPassLists[3].pHead;
    batch.RenderBatches(50, 50, true);
    assert(drawCount == 5 && invalidations == 1 && finishes == 1);
    for (unsigned i = 0; i < 5; ++i)
    {
        const auto& d = draws[i];
        assert(d.pass == &q[i] && d.id == 50 && d.alphaPass && !d.geometryStates);
        assert(d.cull == (i == 1 || i == 2 ? 3u : 1u));
        assert(d.test == (i >= 2) && d.coverage == (i == 2 || i == 3));
        CheckList(groups[0].kPassLists[i], {});
    }
    assert(device.cull == 1 && !device.alpha && !device.coverage && device.coverageChanges == 15);
    assert(!groups[0].ItemUpdateArray);
    assert(!DAT_011ff9d8[4] && !DAT_011ff9d8[19] && !DAT_011ff9d8[20]);

    DAT_011f9421 = DAT_011f94a6 = false;
    batch.RenderBatches(0, 1, false); // First=0 selects the full PC range, including ID 87.
    assert(drawCount == 8 && invalidations == 1 && finishes == 2);
    assert(draws[5].pass == &head && draws[6].pass == &middle && draws[7].pass == &tail);
    assert(!draws[5].alphaPass && device.coverageChanges == 18);
    batch.ClearAllGroups(0);
    assert(!batch.kActivePassIndexList.m_item && !batch.kActivePassIndexList.m_pkNext);

    // Reuse a cached node, prepend ordinary flagged passes, append 0x238..0x23e.
    Pass newer = q[3];
    submit(q[3]);
    assert(groups[0].kPassLists[3].pHead == firstNode);
    submit(newer);
    CheckList(groups[0].kPassLists[3], {&newer, &q[3]});
    Pass a{&geom, 0x238, true, 0, nullptr}, b = a;
    submit(a);
    submit(b);
    CheckList(groups[4].kPassLists[3], {&a, &b});

    shader.fAlpha = 0.5f;
    Pass faded{&geom, 40, true, 0, nullptr};
    submit(faded);
    CheckList(groups[5].kPassLists[0], {&faded});
    batch.AddPassToGroup(&faded, 2);
    CheckList(groups[6].kPassLists[3], {&faded});
    alpha.m_uFlags |= 1;
    batch.AddPassToGroup(&faded, 41);
    CheckList(groups[7].kPassLists[3], {&faded});
    alpha.m_uFlags = 0;
    for (unsigned id : {4u, 5u, 14u, 15u, 0x23au})
    {
        batch.AddPassToGroup(&faded, id);
        unsigned index;
        assert(batch.RenderPassMap.GetAt(id, index));
        CheckList(groups[index].kPassLists[3], {&faded});
    }

    Pass shadow{&geom, 0x231, false, 0, nullptr};
    for (auto* flag : {&accumulator.bWaterReflection, &accumulator.bWaterRefraction})
    {
        *flag = true;
        submit(shadow);
        batch.RenderBatches(shadow.m_usShaderPassType, shadow.m_usShaderPassType, false);
        *flag = false;
        unsigned index;
        assert(batch.RenderPassMap.GetAt(0x231, index) && !groups[index].ItemUpdateArray);
        assert(drawCount == 8);
    }

    unsigned before = finishes;
    ClearPassList(&groups[4].kPassLists[3], 1);
    assert(drawCount == 10 && finishes == before + 2);
    assert(draws[8].pass == &a && draws[9].pass == &b);
    assert(draws[8].id == 0x238 && draws[8].geometryStates && draws[8].alphaPass && draws[8].test);
    ClearPassList(&groups[4].kPassLists[3], 0);
    assert(drawCount == 10 && finishes == before + 2);
    const auto mapped = batch.RenderPassMap.m_kItemCount.m_uiCount;
    batch.ClearAllGroups(0);
    assert(!batch.kActivePassIndexList.m_item && !batch.kActivePassIndexList.m_pkNext);
    assert(mapped == batch.RenderPassMap.m_kItemCount.m_uiCount);
    for (unsigned i = 0; i < mapped; ++i)
    {
        assert(!groups[i].ItemUpdateArray);
        for (auto& list : groups[i].kPassLists)
            CheckList(list, {});
    }
    submit(tail);
    assert(mapped == batch.RenderPassMap.m_kItemCount.m_uiCount);
    assert(batch.kActivePassIndexList.m_item == 87 && !batch.kActivePassIndexList.m_pkNext);
    delete[] groups;
}

int main()
{
    assert(FnvMemory::Initialize());
    InitializeShaderBufferTables();
    CheckMap();
    NiTPointerAllocator<unsigned> pool;
    void* before[32]{};
    for (auto& node : before)
        node = pool.Allocate();
    for (auto node : before)
        pool.Deallocate(node);
    CheckSubmission();
    CheckDispatch();
    CheckRegistration();
    void* after[32]{};
    for (auto& node : after)
    {
        node = pool.Allocate();
        unsigned count = 0;
        for (auto& previous : before)
            if (previous == node)
            {
                ++count;
                previous = nullptr;
            }
        assert(count == 1);
    }
    for (auto node : after)
        pool.Deallocate(node);
    std::puts("Win32 batch dispatch: real UInt map collisions/replacement/miss/teardown, TLS submission, "
              "ID filter, 5 buckets, pass order, alpha exceptions, range, both water flags, "
              "state locks, cached nodes, 6 registration callbacks, immediate lights and 32/32 pool slots passed");
}
