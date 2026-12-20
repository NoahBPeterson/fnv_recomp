// Isolate the native accumulator methods from unrelated rendering dependencies.
// The recording COM endpoints below only belong to this test executable.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Requires Win32 and enabled assertions
#endif
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <new>
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiStream.h"
#include "fnv_d3d9_query.h"
#include "NiDX9Renderer.h"
#include "NiD3DShader.h"
#include "NiD3DShaderConstantMap.h"
#include "NiGeometry.h"
#include "NiCamera.h"
#include "BSShaderAccumulator.h"
#include "Sun.h"
#include "AutoMemContext.h"
#include "NiBound.h"
#include "MemoryManagerGlobals.h"
#include "fnv_native_allocator.h"
#include "fnv_native_pointer_pool.inl"

namespace {
struct Query final : IDirect3DQuery9
{
    unsigned refs = 0, polls = 0, samples = 0;
    HRESULT status = S_OK, begin = S_OK, end = S_OK;
    unsigned defer = 0;
    unsigned beginCount = 0, endCount = 0;
    bool active = false;

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void**) override { return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override
    {
        assert(!active && refs == 1);
        return --refs;
    }
    HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice9**) override { return E_NOTIMPL; }
    D3DQUERYTYPE STDMETHODCALLTYPE GetType() override { return D3DQUERYTYPE_OCCLUSION; }
    DWORD STDMETHODCALLTYPE GetDataSize() override { return sizeof(unsigned); }
    HRESULT STDMETHODCALLTYPE Issue(DWORD flags) override
    {
        assert(refs == 1);
        if (flags == D3DISSUE_BEGIN)
        {
            assert(!active);
            ++beginCount;
            active = SUCCEEDED(begin);
            return begin;
        }
        assert(flags == D3DISSUE_END && active);
        ++endCount;
        active = false;
        return end;
    }
    HRESULT STDMETHODCALLTYPE GetData(void* dest, DWORD bytes, DWORD flags) override
    {
        assert(!active && refs == 1 && bytes == 4 && flags == D3DGETDATA_FLUSH);
        ++polls;
        if (defer)
        {
            --defer;
            return S_FALSE;
        }
        if (status == S_OK)
            *static_cast<unsigned*>(dest) = samples;
        return status;
    }
};

template<class T>
struct Record
{
    alignas(T) unsigned char bytes[sizeof(T)]{};
    T* get(void** slots = nullptr)
    {
        if (slots)
            std::memcpy(bytes, &slots, sizeof(slots));
        return reinterpret_cast<T*>(bytes);
    }
};
Record<BSShaderAccumulator> accumulatorStorage;
Record<NiDX9Renderer> rendererStorage;
Record<NiD3DShader> shaderStorage;
Record<NiD3DShaderConstantMap> maps[2];
Record<NiGeometry> geometryStorage;
Record<NiCamera> cameraStorage;
auto* accumulator = accumulatorStorage.get();
auto* renderer = rendererStorage.get();
auto* shader = shaderStorage.get();
auto* geometry = geometryStorage.get();
auto* camera = cameraStorage.get();
void* deviceSlots[119]{}, *mapSlots[10]{};
void** device = deviceSlots;
Query queries[6];
Query* nextQuery;
unsigned stage = 0;
unsigned draws = 0;
unsigned glareTest = 0;

HRESULT __stdcall createQuery(IDirect3DDevice9* self, D3DQUERYTYPE type, IDirect3DQuery9** result)
{
    assert(self == renderer->pD3DDevice && type == D3DQUERYTYPE_OCCLUSION && result);
    if (!nextQuery)
        return D3DERR_NOTAVAILABLE;
    assert(!nextQuery->refs);
    *result = nextQuery;
    nextQuery->AddRef();
    nextQuery = nullptr;
    return S_OK;
}
void __fastcall reset(NiD3DShaderConstantMap* map, void*)
{
    assert((stage == 2 && map == maps[0].get()) || (stage == 3 && map == maps[1].get()));
    ++stage;
}
} // namespace

NiRenderer* NiRenderer::ms_pRenderer = renderer;
NiShader* BSShaderManager::GetShader(unsigned id)
{
    assert(id == 1);
    stage = 1;
    return shader;
}
void __cdecl ShadowLightShader_EnableConstantsForPass(unsigned id)
{
    assert(id == 9 && stage == 1);
    stage = 2;
}
void NiRenderer::SetCurrentCamera(NiCamera* input)
{
    assert(this == renderer && input == camera && stage == 4);
    stage = 5;
}
void __cdecl BSBatchRenderer_RenderPassImmediately(BSShaderProperty::ShaderPassEntry* pass,
                                                   unsigned id, bool test, bool blend, bool states)
{
    assert(stage == 5 && id == 9 && !test && !blend && !states);
    assert(pass->m_pShaderGeometry == geometry && pass->m_usShaderPassType == 9);
    assert(pass->m_bIsBest && !pass->m_ucLightCount && !pass->m_ppShadowSceneLights);
    assert(queries[0].active || queries[1].active || queries[2].active);
    if (glareTest)
    {
        assert(queries[glareTest].active && FnvMemory::Context() == 0x21);
        assert(geometry->GetWorldScale() == -2.0f);
        if (glareTest == 2)
            geometry->SetWorldScale(3.0f);
    }
    stage = 6;
    ++draws;
}

#include "query_bodies.inl"

static void TestSunQueries()
{
    auto& slots = accumulator->pSunTests;
    accumulator->RenderGeometryPass(geometry, 3, camera);
    accumulator->RenderGeometryPass(geometry, 0, camera); // Creation failed.
    assert(!draws && !slots[0].m_pRenderQuery && !slots[0].m_bQueryPending);
    for (unsigned i = 0; i < 3; ++i)
    {
        nextQuery = &queries[i];
        accumulator->RenderGeometryPass(geometry, i, camera);
        assert(stage == 6 && draws == i + 1 && slots[i].m_bQueryPending);
        assert(queries[i].beginCount == 1 && queries[i].endCount == 1);
        accumulator->RenderGeometryPass(geometry, i, camera);
        assert(draws == i + 1); // already pending
    }
    queries[0].samples = 750;
    queries[1].samples = 1600;
    queries[2].samples = 9;
    queries[2].defer = 1;
    accumulator->UpdateQueries();
    assert(slots[0].m_fQueryValue == 0.5f && slots[0].m_uiQueryFlags == 750);
    assert(slots[1].m_fQueryValue == 0.0f && slots[1].m_uiQueryFlags == 1600);
    assert(slots[2].m_bQueryPending && slots[2].m_uiQueryResult == 1);
    assert(accumulator->bWaitingForSunQueury);
    accumulator->RenderGeometryPass(geometry, 0, camera);
    assert(draws == 3);
    accumulator->UpdateQueries();
    assert(!accumulator->bWaitingForSunQueury);
    assert(accumulator->uiSunPixelCount == 9 && accumulator->fPercentSunOccludedStored == 1.0f);
    for (auto& slot : slots)
        assert(!slot.m_bQueryPending && !slot.m_uiQueryFlags && !slot.m_fQueryValue && slot.m_pRenderQuery);
    accumulator->RenderGeometryPass(geometry, 0, camera); // reuse
    assert(draws == 4 && queries[0].beginCount == 2);
    accumulator->UpdateQueries();
    assert(accumulator->uiSunPixelCount == 750 && accumulator->fPercentSunOccludedStored == 0.5f);
    queries[0].begin = E_FAIL;
    accumulator->RenderGeometryPass(geometry, 0, camera);
    assert(draws == 4 && !slots[0].m_bQueryPending && queries[0].endCount == 2);
    queries[0].begin = S_OK;
    queries[0].end = E_FAIL;
    accumulator->RenderGeometryPass(geometry, 0, camera);
    assert(draws == 5 && !slots[0].m_bQueryPending);
    queries[0].end = S_OK;
    accumulator->RenderGeometryPass(geometry, 1, camera);
    queries[1].status = D3DERR_DEVICELOST;
    accumulator->PollQuery(1);
    assert(!queries[1].refs && !slots[1].m_pRenderQuery && !slots[1].m_bQueryPending);
    queries[2].status = S_FALSE;
    accumulator->RenderGeometryPass(geometry, 2, camera);
    accumulator->UpdateQueries();
    assert(accumulator->bWaitingForSunQueury);
    const unsigned polls[] = {queries[0].polls, queries[1].polls, queries[2].polls};
    accumulator->ClearSunQueries();
    accumulator->ClearSunQueries();
    assert(queries[0].polls == polls[0] + 1 && queries[1].polls == polls[1] && queries[2].polls == polls[2] + 1);
    assert(!accumulator->bWaitingForSunQueury);
    for (auto& slot : slots)
        assert(!slot.m_bQueryPending && !slot.m_pRenderQuery);
}

static void TestGlareHandoff()
{
    Record<Sun> storage;
    auto* sun = storage.get();
    Record<BSShaderAccumulator> priorStorage;
    auto* prior = priorStorage.get();
    const auto context = FnvMemory::Context();
    const auto initialDraws = draws;
    accumulator->m_uiRefCount = prior->m_uiRefCount = 1; // owned by the fixture
    geometry->m_kLocal.m_fScale = 8.0f;
    geometry->SetWorldScale(-50.0f);

    assert(!sun->GetSunOcclusionPercent());
    sun->StartSunOcclusion();
    sun->CalculateSunGlare(1, accumulator, camera); // no geometry
    sun->spSunBase.m_pObject = geometry;
    sun->StopSunOcclusion();
    sun->CalculateSunGlare(1, accumulator, camera); // disabled
    sun->StartSunOcclusion();
    sun->CalculateSunGlare(1, nullptr, camera);
    assert(!sun->spSunAccumulator.m_pObject && initialDraws == draws);
    assert(geometry->GetWorldScale() == -50.0f && context == FnvMemory::Context());

    sun->spSunAccumulator = prior;
    assert(prior->m_uiRefCount == 2);
    queries[1].status = queries[2].status = S_OK;
    queries[1].samples = 750;
    queries[2].samples = 1500;
    for (unsigned test = 1; test <= 2; ++test)
    {
        nextQuery = &queries[test];
        glareTest = test;
        sun->CalculateSunGlare(test, accumulator, camera);
        glareTest = 0;
        assert(draws == initialDraws + test && accumulator->pSunTests[test].m_bQueryPending);
        assert(sun->spSunAccumulator.m_pObject == accumulator);
        assert(prior->m_uiRefCount == 1 && accumulator->m_uiRefCount == 2);
        assert(geometry->GetWorldScale() == (test == 1 ? -50.0f : 75.0f));
        assert(geometry->m_kLocal.m_fScale == 8.0f && context == FnvMemory::Context());
    }
    sun->StopSunOcclusion();
    assert(!sun->bDoOcclusionTests && sun->spSunAccumulator.m_pObject == accumulator);
    sun->StartSunOcclusion(); // collect both pending results
    assert(sun->bDoOcclusionTests && sun->GetSunOcclusionPercent() == 0.5f);
    assert(accumulator->uiSunPixelCount == 750 && context == FnvMemory::Context());
    accumulator->ClearSunQueries();
    sun->spSunAccumulator = static_cast<BSShaderAccumulator*>(nullptr);
    assert(accumulator->m_uiRefCount == 1);
    std::puts("PASS Win32 Sun: occlusion gating, test indices, signed world scale, reread and ownership");
}

static void TestBoundVolumes()
{
    auto& list = accumulator->ReferenceVolumeList;
    auto before = g_memoryManager.iSysAllocBytes;
    NiBound bound;
    bound.m_kCenter.x = 1;
    bound.m_kCenter.y = 2;
    bound.m_kCenter.z = 3;
    bound.m_fRadius = 4;
    assert(!accumulator->CheckVolumeState(21, true));
    for (unsigned i = 0; i < 3; ++i)
    {
        accumulator->AddAndUpdateBoundVolume(20 + i, bound, false);
        auto* volume = list.m_pkHead->m_element;
        assert(volume->runTest && !volume->pending && !volume->occluded && !volume->samples);
        assert(FnvMemory::Size(volume) == sizeof(*volume) && !volume->query);
        nextQuery = &queries[3+i];
        volume->query = new RenderQuery(renderer->pD3DDevice);
        volume->pending = true;
    }
    auto* middle = list.m_pkHead->m_pkNext;
    auto* volume = middle->m_element;
    bound.m_fRadius = 7;
    assert(volume->radius == 4);
    accumulator->AddAndUpdateBoundVolume(21, bound, false);
    assert(list.m_kItemCount.m_uiCount == 3 && middle->m_element == volume);
    assert(!volume->runTest && volume->pending && volume->radius == 7 && volume->center.y == 2);

    DAT_011f9fc3 = true;
    assert(!accumulator->CheckVolumeState(21, false) && !queries[4].polls && volume->pending);
    queries[4].status = S_FALSE;
    assert(!accumulator->CheckVolumeState(21, true) && queries[4].polls && volume->pending);
    assert(accumulator->uiLastOcclusionRef != 21);
    queries[4].status = S_OK;
    queries[4].defer = 1;
    const unsigned prior = queries[4].polls;
    assert(accumulator->CheckVolumeState(21, true) && !volume->pending && !volume->samples);
    assert(queries[4].polls == prior + 2);
    assert(accumulator->CheckVolumeState(21, true) && queries[4].polls == prior + 2);
    accumulator->RemoveBoundVolume(21);
    accumulator->RemoveBoundVolume(21);
    assert(!queries[4].refs && queries[4].polls == prior + 2 && !FnvMemory::Size(volume));
    assert(list.m_pkHead->m_pkNext == list.m_pkTail && list.m_pkTail->m_pkPrev == list.m_pkHead);
    queries[3].status = D3DERR_DEVICELOST;
    assert(!accumulator->CheckVolumeState(20, true));
    assert(!queries[3].refs && queries[3].polls == 1 && !list.m_pkTail->m_element->query);
    assert(list.m_pkTail->m_element->samples == 999999);
    DAT_011f9fc3 = false;
    DAT_011f9fc4 = true;
    assert(!accumulator->CheckVolumeState(22, true) && !queries[5].polls);
    assert(list.m_pkHead->m_element->samples == 999999);
    accumulator->RemoveBoundVolume(20);
    assert(list.m_kItemCount.m_uiCount == 1 && list.m_pkHead == list.m_pkTail);
    auto* recycled = list.m_pkHead;
    accumulator->ClearAllBoundVolumes();
    assert(!queries[5].refs && !queries[5].polls);
    accumulator->AddAndUpdateBoundVolume(24, bound, true);
    assert(list.m_pkHead == recycled && !list.m_pkHead->m_pkNext && !list.m_pkHead->m_pkPrev);
    accumulator->ClearAllBoundVolumes();
    accumulator->ClearAllBoundVolumes();
    assert(!list.m_pkHead && !list.m_pkTail && !list.m_kItemCount.m_uiCount);
    assert(g_memoryManager.iSysAllocBytes == before);
}

int main()
{
    deviceSlots[118] = reinterpret_cast<void*>(createQuery);
    renderer->pD3DDevice = reinterpret_cast<IDirect3DDevice9*>(&device);
    mapSlots[9] = reinterpret_cast<void*>(reset);
    shader->m_spVertexConstantMap.m_pObject = maps[0].get(mapSlots);
    shader->m_spPixelConstantMap.m_pObject = maps[1].get(mapSlots);
    TestSunQueries();
    TestGlareHandoff();
    TestBoundVolumes();
    for (auto& query : queries)
        assert(query.refs == 0);
    std::puts("PASS Win32 accumulator sun and bound queries: pending, ready, error, cleanup");
}
