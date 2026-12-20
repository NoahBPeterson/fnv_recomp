// Win32 lifetime fixture. Exercise the production accumulator and its CPU
// dependencies, not the unrelated scene hierarchy or hardware rendering.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Requires Win32 and enabled assertions.
#endif
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define FNV64_NIPOINTER_INLINE_BODIES
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <new>
#include <thread>
#include "fnv_d3d9_query.h"
#include "fnv_native_allocator.h"
#include "MemoryManager.h"
#include "NiMemObject.h"
#include "NiPointer.h"
#include "NiPoint3.h"
#include "NiTListItem.h"
#include "NiTPointerList.h"
#include "NiTPointerMap.h"
#include "BSInstanceRendering.h"
#include "BSBatchRendererIndex.h"
#include "BSBatchPassList.h"
#include "imagespaceeffectparam.h"

extern MemoryManager g_memoryManager;
namespace BSStageState { unsigned maxBlendStages = 8; }
class BSShaderProperty { public: class ShaderPassEntry; };
class NiAVObject {};
class ShadowSceneNode;
class ReferenceVolume;

// The base hierarchy has its own CPU test. Preserve its PC extent and
// allocation policy here; the derived fields and methods are extracted.
class NiAlphaAccumulator : public NiMemObject
{
    unsigned char storage[0x30];
public:
    virtual ~NiAlphaAccumulator() = default;
    virtual bool AddShared(NiAVObject*) = 0;
    virtual void ClearSharedMap() = 0;
};
static_assert(sizeof(NiAlphaAccumulator) == 0x34);

struct ReferenceRecorder
{
    unsigned holds = 0, drops = 0;
    void IncRefCount() { ++holds; }
    void DecRefCount() { assert(drops < holds); ++drops; }
    void CheckReleased() const { assert(holds == 1 && drops == 1); }
};
class NiGeometry : public ReferenceRecorder {};
class ShadowSceneLight : public ReferenceRecorder {};
class BSRenderedTexture : public ReferenceRecorder {};

struct RenderLog
{
    unsigned started = 0, finished = 0, failAt = 0;
    void* slots[2]{};
};
static RenderLog renderLog;
class BSBatchRenderer : public NiMemObject
{
public:
    unsigned passCount;
    int mode;
    BSBatchRenderer(unsigned passes, int creationMode) : passCount(passes), mode(creationMode)
    {
        assert(renderLog.started < 2);
        renderLog.slots[renderLog.started++] = this;
        if (renderLog.failAt == renderLog.started)
            throw std::bad_alloc();
    }
    ~BSBatchRenderer()
    {
        assert(renderLog.finished < renderLog.started);
        assert(renderLog.slots[renderLog.finished++] == this);
    }
};

#include "accumulator_bodies.inl"
static_assert(sizeof(BSShaderAccumulator) == 0x280);
static_assert(offsetof(BSShaderAccumulator, pSunTests) == 0x48);
static_assert(offsetof(BSShaderAccumulator, usQueryCount) == 0x88);
static_assert(offsetof(BSShaderAccumulator, usQuerySize) == 0x8a);
static_assert(offsetof(BSShaderAccumulator, ppOcclusionQuery) == 0x8c);
static_assert(offsetof(BSShaderAccumulator, pRenderedGeometryCache) == 0x9c);
static_assert(offsetof(BSShaderAccumulator, ReferenceVolumeList) == 0x140);
static_assert(offsetof(BSShaderAccumulator, pBatchRenderer) == 0x174);
static_assert(offsetof(BSShaderAccumulator, kAlphaRenderPass) == 0x1a4);
static_assert(offsetof(BSShaderAccumulator, kRoomSharedMap) == 0x1b4);
static_assert(offsetof(BSShaderAccumulator, BSCPSharedCrit) == 0x200);

// Use the real RenderQuery owner and record only the device and query COM boundary.
#include "recording_query.inl"
static Query* nextQuery;
static HRESULT __stdcall CreateQuery(IDirect3DDevice9*, D3DQUERYTYPE type, IDirect3DQuery9** result)
{
    assert(type == D3DQUERYTYPE_OCCLUSION && result && nextQuery && !nextQuery->refs);
    *result = nextQuery;
    nextQuery->AddRef();
    return S_OK;
}
static RenderQuery* MakeQuery(Query& query)
{
    void* slots[119]{};
    slots[118] = reinterpret_cast<void*>(&CreateQuery);
    void** device = slots;
    nextQuery = &query;
    auto* owner = new RenderQuery(reinterpret_cast<IDirect3DDevice9*>(&device));
    nextQuery = nullptr;
    assert(owner->Valid() && query.refs == 1);
    return owner;
}

template<class T> static NiTListItem<T*>* MakeNode(T* value)
{
    NiTPointerAllocator<unsigned> pool;
    return ::new (pool.Allocate()) NiTListItem<T*>{nullptr, nullptr, value};
}
template<class T> static void Append(NiTPointerList<T*>& list, T* value)
{
    auto* node = MakeNode(value);
    node->m_pkPrev = list.m_pkTail;
    if (list.m_pkTail)
        list.m_pkTail->m_pkNext = node;
    else
        list.m_pkHead = node;
    list.m_pkTail = node;
    ++list.m_kItemCount.m_uiCount;
}

static void FillCache(BSBatchRenderer__PassList& cache, NiGeometry* geometry)
{
    assert(!cache.pHead && !cache.pTail && !cache.m_pCachedListItems && !cache.Allocator.ItemUpdateArray);
    auto* live = MakeNode(geometry);
    auto* cached = MakeNode(geometry);
    live->m_pkNext = cached;
    cache.pHead = cache.pTail = live;
    cache.m_pCachedListItems = cached;
    cache.Allocator.ItemUpdateArray = 1;
}

static void CheckLifetime(BSShaderManager::BATCHRENDERER_CREATION_MODE mode, unsigned count, unsigned passes)
{
    NiTPointerAllocator<unsigned> pool;
    // Eight live/cached pairs, two fog nodes, two volumes, one shared-room entry.
    void* slots[21];
    for (void*& slot : slots)
        slot = pool.Allocate();
    for (void* slot : slots)
        pool.Deallocate(slot);

    renderLog = {};
    BSBatchRendererIndex = 17;
    auto* owner = new BSShaderAccumulator(mode, count, passes);
    assert(BSBatchRendererIndex == 0 && renderLog.started == count);
    assert(owner->uiBatchRendererCount == count && owner->uiBatchRendererPassCount == passes);
    assert(!owner->bDoDepthPasses && owner->bAccumulate && !owner->b1stPerson && owner->bRenderNoShader);
    assert(owner->eRenderMode == 0 && owner->bRenderDecals);
    assert(owner->kSilhouetteColor.r == 0.3f && owner->kSilhouetteColor.g == 0.3f);
    assert(owner->kSilhouetteColor.b == 0.3f && owner->kSilhouetteColor.a == 1.f);
    assert(!owner->uiSunPixelCount && !owner->bWaitingForSunQueury && owner->fPercentSunOccludedStored == 1.f);
    assert(!owner->uiLastOcclusionRef && !owner->bLastOcclusionResult);
    assert(!owner->spBoundTestGeometry.m_pObject && !owner->spWaterFogRenderTarget.m_pObject);
    assert(!owner->spShadowLight.m_pObject);
    assert(!owner->pVolumetricFogGeometry.m_pkHead && !owner->pVolumetricFogGeometry.m_kItemCount.m_uiCount);
    assert(!owner->ReferenceVolumeList.m_pkHead && !owner->ReferenceVolumeList.m_kItemCount.m_uiCount);
    assert(owner->usQuerySize == 50 && owner->usQueryCount == 0);
    assert(FnvMemory::Size(owner->ppOcclusionQuery) >= 50 * sizeof(void*));
    for (unsigned i = 0; i < 50; ++i)
        assert(!owner->ppOcclusionQuery[i]);
    RenderQuery borrowed(nullptr);
    owner->ppOcclusionQuery[49] = &borrowed;

    assert(owner->pInstanceRenderer && sizeof(BSInstanceRendering) == sizeof(void*));
    void* stages;
    std::memcpy(&stages, owner->pInstanceRenderer, sizeof(stages));
    assert(FnvMemory::Size(stages) >= 4 * BSStageState::maxBlendStages);
    assert(FnvMemory::Size(owner->puicurrentPassA) >= count * sizeof(unsigned));
    assert(FnvMemory::Size(owner->picurrentBucketA) >= count * sizeof(int));
    assert(FnvMemory::Size(owner->pbcurrentFirstPassA) >= count);
    assert(FnvMemory::Size(owner->pbcurrentActiveA) >= count);
    for (unsigned i = 0; i < count; ++i)
    {
        const auto* batch = owner->pBatchRenderer[i];
        assert(batch && batch == renderLog.slots[i] && batch->mode == mode && batch->passCount == passes);
        owner->puicurrentPassA[i] = 100 + i;
        owner->picurrentBucketA[i] = -1;
        owner->pbcurrentFirstPassA[i] = true;
        owner->pbcurrentActiveA[i] = false;
    }
    assert(count == 2 || !owner->pBatchRenderer[1]);
    assert(owner->puicurrentPassA[0] == 100 && owner->picurrentBucketA[0] == -1);
    assert(owner->pbcurrentFirstPassA[0] && !owner->pbcurrentActiveA[0]);

    NiAVObject room;
    assert(owner->kRoomSharedMap.m_uiHashSize == 37 && owner->AddShared(&room));
    assert(!owner->AddShared(&room));
    owner->ClearSharedMap();
    assert(owner->AddShared(&room));
    NiGeometry geometry;
    ShadowSceneLight light;
    BSRenderedTexture fog;
    owner->spBoundTestGeometry = &geometry;
    owner->spShadowLight = &light;
    owner->spWaterFogRenderTarget = &fog;
    Append(owner->pVolumetricFogGeometry, &geometry);
    Append(owner->pVolumetricFogGeometry, &geometry);
    for (unsigned i = 0; i < 4; ++i)
    {
        FillCache(owner->pRenderedGeometryCache[i], &geometry);
        FillCache(owner->pRendered1stPersonGeometryCache[i], &geometry);
    }
    auto& pass = owner->kAlphaRenderPass;
    assert(pass.m_usShaderPassType == 0x2f5 && pass.m_bIsBest && !pass.m_bRendered && !pass.m_pShaderGeometry);
    assert(!pass.m_ucLightCount && !pass.m_ucLightCapacity && !pass.m_ppShadowSceneLights);
    pass.m_ppShadowSceneLights = reinterpret_cast<ShadowSceneLight**>(new BSShaderPropertyLightSlot[2]);
    pass.m_ucLightCapacity = 2;
    pass.m_ppShadowSceneLights[0] = &light;

    Query queries[5];
    ReferenceVolume* volumes[2];
    for (unsigned i = 0; i < 2; ++i)
    {
        volumes[i] = new ReferenceVolume{};
        volumes[i]->query = MakeQuery(queries[i]);
        volumes[i]->pending = true;
        Append(owner->ReferenceVolumeList, volumes[i]);
    }
    for (unsigned i = 0; i < 3; ++i)
    {
        auto& state = owner->pSunTests[i];
        assert(!state.m_pRenderQuery && !state.m_bQueryPending && !state.m_fQueryValue);
        state.m_pRenderQuery = MakeQuery(queries[i + 2]);
        state.m_bQueryPending = true;
    }
    void* tracked[] = {owner, owner->ppOcclusionQuery, stages, owner->pInstanceRenderer,
        owner->puicurrentPassA, owner->picurrentBucketA, owner->pbcurrentFirstPassA, owner->pbcurrentActiveA,
        owner->kRoomSharedMap.m_ppkHashTable, pass.m_ppShadowSceneLights, volumes[0], volumes[1],
        volumes[0]->query, volumes[1]->query, owner->pSunTests[0].m_pRenderQuery,
        owner->pSunTests[1].m_pRenderQuery, owner->pSunTests[2].m_pRenderQuery};
    for (void* address : tracked)
        assert(FnvMemory::Size(address));
    delete static_cast<NiAlphaAccumulator*>(owner);
    for (void* address : tracked)
        assert(!FnvMemory::Size(address));
    for (unsigned i = 0; i < count; ++i)
        assert(!FnvMemory::Size(renderLog.slots[i]));
    assert(renderLog.finished == count);
    geometry.CheckReleased();
    light.CheckReleased();
    fog.CheckReleased();
    for (auto& query : queries)
        assert(!query.refs && !query.polls);
    void* returned[21];
    for (void*& slot : returned)
        slot = pool.Allocate();
    for (void* slot : slots)
    {
        int matches = 0;
        for (void* actual : returned)
            matches += actual == slot;
        assert(matches == 1);
    }
    for (void* slot : returned)
        pool.Deallocate(slot);
}

static void CheckClearAllQueries()
{
    renderLog = {};
    Query queries[6];
    queries[1].defer = 1;       // S_FALSE: still release after one flush.
    queries[4].status = E_FAIL; // Device failure likewise never blocks teardown.
    BSShaderAccumulator owner(BSShaderManager::BRCM_NORMAL, 1, 759);
    owner.usQueryCount = 2;
    auto** slots = owner.ppOcclusionQuery;
    slots[0] = MakeQuery(queries[0]);
    slots[49] = MakeQuery(queries[1]); // Reach the last slot despite a smaller count.
    owner.bWaitingForSunQueury = true;
    owner.pSunTests[0].m_pRenderQuery = MakeQuery(queries[2]);
    owner.pSunTests[2].m_pRenderQuery = MakeQuery(queries[3]);
    for (auto& test : owner.pSunTests)
        test.m_bQueryPending = true;
    auto* first = new ReferenceVolume{};
    auto* last = new ReferenceVolume{};
    first->query = MakeQuery(queries[4]);
    last->query = MakeQuery(queries[5]);
    first->pending = true;
    last->samples = 23;
    auto& list = owner.ReferenceVolumeList;
    Append(list, first);
    Append(list, static_cast<ReferenceVolume*>(nullptr));
    Append(list, new ReferenceVolume{});
    Append(list, last);
    auto* head = list.m_pkHead;
    auto* tail = list.m_pkTail;
    void* released[] = {slots, slots[0], slots[49], owner.pSunTests[0].m_pRenderQuery,
                        owner.pSunTests[2].m_pRenderQuery, first->query, last->query};
    owner.ClearAllQueries();
    assert(!owner.ppOcclusionQuery && !owner.usQuerySize && !owner.usQueryCount);
    assert(!owner.bWaitingForSunQueury);
    assert(!owner.pSunTests[0].m_pRenderQuery && !owner.pSunTests[2].m_pRenderQuery);
    assert(!owner.pSunTests[0].m_bQueryPending && !owner.pSunTests[2].m_bQueryPending);
    assert(owner.pSunTests[1].m_bQueryPending); // PC only touches occupied sun slots.
    assert(list.m_kItemCount.m_uiCount == 4 && list.m_pkHead == head && list.m_pkTail == tail);
    assert(head->m_element == first && tail->m_element == last);
    assert(!first->query && !last->query && first->pending && last->samples == 23);
    for (void* address : released)
        assert(!FnvMemory::Size(address));
    owner.ClearAllQueries();
    for (auto& query : queries)
        assert(!query.refs && query.polls == 1);
    owner.ClearAllBoundVolumes();
    assert(!list.m_pkHead && !list.m_pkTail && !list.m_kItemCount.m_uiCount);
    owner.ClearAllQueries();
}

int main()
{
    assert(FnvMemory::Initialize());
    CheckLifetime(BSShaderManager::BRCM_NORMAL, 1, 759);
    CheckLifetime(BSShaderManager::BRCM_NO_GROUPS, 1, 4);
    BSBatchRendererIndex = 7;
    std::thread worker([] { CheckLifetime(BSShaderManager::BRCM_NORMAL, 2, 759); });
    worker.join();
    assert(BSBatchRendererIndex == 7);
    CheckClearAllQueries();
    renderLog = {};
    renderLog.failAt = 2;
    try
    {
        delete new BSShaderAccumulator(BSShaderManager::BRCM_NORMAL, 2, 759);
        assert(false);
    }
    catch (const std::bad_alloc&)
    {
        assert(renderLog.started == 2 && renderLog.finished == 1);
        assert(!FnvMemory::Size(renderLog.slots[0]) && !FnvMemory::Size(renderLog.slots[1]));
    }
    std::puts("Win32 shader accumulator: 1/759, 1/4, 2/759, TLS, query cleanup and renderer unwind passed");
}
