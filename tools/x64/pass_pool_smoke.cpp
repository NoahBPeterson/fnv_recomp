// Win32 pass lifecycle. Only device and renderer interactions are recorded.
// Pools, state, array management and object lifetimes are production code.
#if !defined(_M_IX86) || defined(NDEBUG) || defined(INJECT_GROUP_FAILURE)
#error Win32 with active checks and the production stage group required
#endif
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include "fnv_x64.h"
#include <windows.h>
#include <d3d9.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include "BSRenderStateGroupPool.h"
#include "BSShaderPassPool.h"
#include "NiFixedString.h"
#include "NiShaderConstantRelease.h"
#include "WaterPassState.h"
#include "NiD3DShaderProgram.h"
#include "NiD3DPixelShader.h"
#include "NiD3DVertexShader.h"
#include "NiD3DShaderConstantMap.h"
#include "NiGeometry.h"
#include "NiGeometryBufferData.h"
#include "fnv_native_allocator.h"
#include "fnv_dx9_render_state_bridge.h"

struct RecordingDevice
{
    unsigned references = 1, vertexSets = 0, pixelSets = 0, modeChanges = 0;
    unsigned unbound = 0, disabledColor = 0, disabledAlpha = 0, clearedTransform = 0;
    bool software = false, mixed = false;

    ULONG AddRef() { return ++references; }
    ULONG Release() { assert(references); return --references; }
    HRESULT GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS* info)
    {
        info->BehaviorFlags = mixed ? D3DCREATE_MIXED_VERTEXPROCESSING : D3DCREATE_HARDWARE_VERTEXPROCESSING;
        return S_OK;
    }
    BOOL GetSoftwareVertexProcessing() { return software; }
    HRESULT SetSoftwareVertexProcessing(BOOL value)
    {
        assert(mixed);
        software = value != FALSE;
        ++modeChanges;
        return S_OK;
    }
    HRESULT SetVertexShader(IDirect3DVertexShader9* value)
    {
        assert(!value);
        ++vertexSets;
        return S_OK;
    }
    HRESULT SetPixelShader(IDirect3DPixelShader9* value)
    {
        assert(!value);
        ++pixelSets;
        return S_OK;
    }
    HRESULT SetTexture(unsigned stage, IDirect3DBaseTexture9* value)
    {
        assert(!value && stage < 16);
        unbound |= 1u << stage;
        return S_OK;
    }
    HRESULT SetTextureStageState(unsigned stage, D3DTEXTURESTAGESTATETYPE key, DWORD value)
    {
        assert(stage < 8);
        switch (key)
        {
        case D3DTSS_COLOROP:
            assert(value == D3DTOP_DISABLE);
            disabledColor |= 1u << stage;
            break;
        case D3DTSS_ALPHAOP:
            assert(value == D3DTOP_DISABLE);
            disabledAlpha |= 1u << stage;
            break;
        case D3DTSS_TEXTURETRANSFORMFLAGS:
            assert(value == D3DTTFF_DISABLE);
            clearedTransform |= 1u << stage;
            break;
        default:
            std::abort();
        }
        return S_OK;
    }
    HRESULT SetRenderState(D3DRENDERSTATETYPE key, DWORD value)
    {
        assert(key == D3DRS_ZENABLE && value == D3DZB_TRUE);
        return S_OK;
    }

    // No geometry, shader code or textures are bound in this test.
    HRESULT SetFVF(unsigned) { std::abort(); }
    HRESULT SetVertexDeclaration(IDirect3DVertexDeclaration9*) { std::abort(); }
    HRESULT SetSamplerState(unsigned, D3DSAMPLERSTATETYPE, DWORD) { std::abort(); }
    HRESULT SetTransform(D3DTRANSFORMSTATETYPE, const D3DMATRIX*) { std::abort(); }
};

#define IDirect3DDevice9 RecordingDevice
#include "fnv_dx9_render_state.h"
class NiDX9Renderer
{
public:
    RecordingDevice* pD3DDevice;
    FnvStartup::DX9RenderState* pRenderState;
    unsigned GetFlags() const { std::abort(); }
};
IDirect3DBaseTexture9* BSStageState::GetTextureData(NiDX9Renderer&, NiTexture&, bool&, bool&)
{
    std::abort();
}
char* NiGlobalStringTable::ms_pcEmptyString = nullptr;
bool NiShaderFactory_ReleaseGlobalShaderConstant(const NiFixedString*) { std::abort(); }

#include "pass_pool.inl"
#undef IDirect3DDevice9
#include "NiAlphaProperty.h"
#include "fragment_pass.inl"

static void CheckSetup(NiD3DPass& pass, RecordingDevice& gpu, unsigned blendStages)
{
    auto setup = [&] {
        return pass.SetupRenderingPass(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, 0);
    };

    pass.m_bSoftwareVP = true;
    assert(setup() == 0);
    assert(!gpu.software && !gpu.vertexSets && !gpu.pixelSets && !gpu.modeChanges);
    assert(gpu.unbound == 0x1c); // disabled slots 0 and 1 consumed; remaining samplers 2-4
    const unsigned remaining = ((1u << blendStages) - 1) & ~3u;
    assert(gpu.disabledColor == remaining && gpu.disabledAlpha == remaining && gpu.clearedTransform == remaining);

    assert(pass.SetupShaderPrograms(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, 0) == 0);
    assert(gpu.vertexSets == 1 && gpu.pixelSets == 1);
    gpu.mixed = true;
    assert(setup() == 0);
    assert(gpu.software && gpu.vertexSets == 2 && gpu.modeChanges == 1);
    assert(setup() == 0);
    assert(gpu.vertexSets == 2 && gpu.modeChanges == 1);
    assert(pass.PostProcessRenderingPass(0) == 0);
}

static void ReleasePass(NiD3DPass*& slot)
{
    auto* active = slot;
    slot = nullptr;
    assert(active && active->m_uiRefCount == 1);
    ReleaseShaderPass(active);
}

static void CheckNoLightingPasses()
{
    NiD3DRenderStateGroup_InitializePools();
    fnv_00e80150::NiD3DPass_InitializePools();
    auto& pool = *DAT_0126f72c;
    {
        NiPointer<NiD3DPass> active[30];
        for (auto& slot : active)
        {
            NiD3DPass::CreateD3DPass(slot);
            assert(slot.m_pObject && slot.m_pObject->m_uiRefCount == 1);
        }
        assert(pool.available == 26);
        auto* first = active[0].m_pObject;
        {
            NiPointer<NiD3DPass> owner;
            owner = first;
            owner = first;
            assert(first->m_uiRefCount == 2 && pool.available == 26);
        }
        assert(first->m_uiRefCount == 1 && pool.available == 26);
        active[1] = first;
        assert(first->m_uiRefCount == 2 && pool.available == 27);
        active[1] = static_cast<NiD3DPass*>(nullptr);
        assert(first->m_uiRefCount == 1 && pool.available == 27);
        NiD3DPass::CreateD3DPass(active[0]);
        assert(!first->m_uiRefCount && active[0].m_pObject != first && pool.available == 27);
    }
    assert(pool.available == 56 && DAT_0126f718->available == 56);
    ClearSpawnedObject();
    NiD3DRenderStateGroup_ShutdownPools();
}

// Exercise both the typed pass and the prefix used by ShadowLightShader.
template <class Pass>
static void CheckStageArray(Pass& pass)
{
    auto& slots = pass.m_kStages;
    unsigned texture = 0; // The pass borrows this pointer; it must not dereference it.
    StageReturn* first = nullptr;
    StageReturn* last = nullptr;
    AssignStageFromPool(first);
    AssignStageFromPool(last);
    first->m_pkTexture = &texture;
    pass.NiD3DPass_SetStage(5, first);
    assert(!slots.m_usSize && first->m_uiRefCount == 1 && !pass.m_uiStageCount);
    pass.NiD3DPass_SetStage(0, first);
    pass.NiD3DPass_SetStage(0, first);
    assert(first->m_uiRefCount == 2 && slots.m_usSize == 1 && slots.m_usESize == 1);
    assert(pass.m_uiStageCount == 2 && pass.m_uiCurrentStage == 1 && pass.m_uiTexturesPerPass == 2);
    first->DecRefCount();

    // Skipping slots grows by index + growBy, retaining the existing stage.
    pass.NiD3DPass_SetStage(4, last);
    last->DecRefCount();
    assert(slots.m_usMaxSize == 8 && slots.m_usSize == 5 && slots.m_usESize == 2);
    assert(first->m_uiRefCount == 1 && slots.m_pBase[0].m_pObject == first);
    assert(last->m_uiRefCount == 1 && slots.m_pBase[4].m_pObject == last);
    assert(pass.m_uiCurrentStage == 1 && last->m_uiStage == 4);
    for (unsigned i = 1; i < 8; ++i)
        assert(i == 4 || !slots.m_pBase[i].m_pObject);

    pass.NiD3DPass_SetStage(1, first);
    assert(first->m_uiRefCount == 2 && slots.m_usESize == 3 && pass.m_uiCurrentStage == 2);
    pass.NiD3DPass_SetStage(1, last);
    assert(first->m_uiRefCount == 1 && last->m_uiRefCount == 2 && slots.m_usESize == 3);
    pass.NiD3DPass_SetStage(1, nullptr);
    pass.NiD3DPass_SetStage(1, nullptr);
    assert(last->m_uiRefCount == 1 && slots.m_usESize == 2 && pass.m_uiCurrentStage == 1);
    assert(pass.m_uiStageCount == 5 && pass.m_uiTexturesPerPass == 3);
    auto* base = slots.m_pBase;
    slots.SetSize(8);
    assert(slots.m_pBase == base);
    slots.SetSize(2);
    assert(slots.m_usMaxSize == 2 && slots.m_usSize == 2 && slots.m_usESize == 1);
    assert(first->m_uiRefCount == 1 && !last->m_uiRefCount && DAT_0126f6cc->available == 7);
    slots.SetSize(0);
    assert(!slots.m_usMaxSize && !slots.m_usSize && !slots.m_usESize && !slots.m_pBase);
    assert(!first->m_uiRefCount && DAT_0126f6cc->available == 8);
}

static void CheckFragmentBlend()
{
    using Alpha = NiAlphaProperty;
    static constexpr DWORD expected[] = {
        D3DBLEND_ONE, D3DBLEND_ZERO, D3DBLEND_SRCCOLOR, D3DBLEND_INVSRCCOLOR,
        D3DBLEND_DESTCOLOR, D3DBLEND_INVDESTCOLOR, D3DBLEND_SRCALPHA,
        D3DBLEND_INVSRCALPHA, D3DBLEND_DESTALPHA, D3DBLEND_INVDESTALPHA, D3DBLEND_SRCALPHASAT
    };
    auto* group = DAT_0126f74c->m_pkRenderStateGroup;
    auto check = [group](DWORD key, DWORD value) {
        bool saved = false;
        auto* entry = group->FindRenderStateEntry(key, saved);
        assert(entry && saved && entry->value == value);
    };
    assert(!NiDX9FragmentShader_SetAlphaBlend(1, true, false, Alpha::ALPHA_ONE, false, Alpha::ALPHA_ZERO));
    assert(!group->savedCount && !group->ordinaryCount);
    for (unsigned i = 0; i != Alpha::ALPHA_MAX_MODES; ++i)
    {
        auto src = static_cast<Alpha::AlphaFunction>(i);
        auto dst = static_cast<Alpha::AlphaFunction>(10 - i);
        assert(NiDX9FragmentShader_SetAlphaBlend(0, true, false, src, false, dst));
        assert(group->savedCount == 3 && !group->ordinaryCount);
        check(D3DRS_ALPHABLENDENABLE, 1);
        check(D3DRS_SRCBLEND, expected[i]);
        check(D3DRS_DESTBLEND, expected[10 - i]);
        assert(NiDX9FragmentShader_SetAlphaBlend(0, false, true, src, true, dst));
        check(D3DRS_ALPHABLENDENABLE, 0);
        check(D3DRS_SRCBLEND, expected[i]);
        check(D3DRS_DESTBLEND, expected[10 - i]);
        assert(NiDX9FragmentShader_SetAlphaBlend(0, true, true, src, false, dst));
        assert(group->savedCount == 2);
        check(D3DRS_DESTBLEND, expected[10 - i]);
        assert(NiDX9FragmentShader_SetAlphaBlend(0, true, false, src, true, dst));
        assert(group->savedCount == 2);
        check(D3DRS_SRCBLEND, expected[i]);
        assert(NiDX9FragmentShader_SetAlphaBlend(0, true, true, src, true, dst));
        assert(group->savedCount == 1 && !group->ordinaryCount);
        check(D3DRS_ALPHABLENDENABLE, 1);
    }
}

// Keep a reference outside the pass. The isolated test needs only the observable
// program type and reference counters, not a GPU device or shader bytecode.
template<class T> struct HeldResource
{
    alignas(T) unsigned char layout[sizeof(T)]{};
    T* object = reinterpret_cast<T*>(layout);
    HeldResource() { object->m_uiRefCount = 1; }
    ~HeldResource() { assert(object->m_uiRefCount == 1); }
};

static void CheckFragment()
{
    assert(!DAT_0126f74c);
    assert(!NiDX9FragmentShader_BindGPUProgram(0, nullptr, nullptr));
    assert(!NiDX9FragmentShader_SetAlphaBlend(0, false, true, NiAlphaProperty::ALPHA_ONE,
                                               true, NiAlphaProperty::ALPHA_ZERO));
    auto& pool = *DAT_0126f72c;
    unsigned id = ~0u;
    assert(NiDX9FragmentShader_AppendRenderPass(&id));
    assert(!id && DAT_0126f74c && !DAT_0126f74c->m_uiRefCount);
    assert(pool.available == 8 && !DAT_0126f74c->m_pkRenderStateGroup);
    id = 42;
    assert(!NiDX9FragmentShader_AppendRenderPass(&id) && id == 42);
    assert(pool.freeList[pool.available - 1] == DAT_0126f74c);
    // Test the following calls on an owned slot, not the released borrow.
    NiD3DPass* pass = nullptr;
    NiD3DPass::CreateD3DPass(pass);
    assert(pass && pass->m_uiRefCount == 1 && pool.available == 7);
    DAT_0126f74c = pass;
    D3DRenderStateGroup::ReleaseRenderStateGroup(pass->m_pkRenderStateGroup);
    pass->m_pkRenderStateGroup = nullptr;
    assert(NiDX9FragmentShader_SetAlphaBlend(0, false, true, NiAlphaProperty::ALPHA_ONE,
                                             true, NiAlphaProperty::ALPHA_ZERO));
    assert(pass->m_pkRenderStateGroup && pass->m_pkRenderStateGroup->savedCount == 1);
    pass->m_pkRenderStateGroup->RemoveRenderState(D3DRS_ALPHABLENDENABLE);
    CheckFragmentBlend();

    HeldResource<NiD3DVertexShader> vertex, replacement;
    HeldResource<NiD3DPixelShader> pixel;
    HeldResource<NiD3DShaderConstantMap> first, second;
    vertex.object->m_eProgramType = NiGPUProgram::PROGRAM_VERTEX;
    pixel.object->m_eProgramType = NiGPUProgram::PROGRAM_PIXEL;
    replacement.object->m_eProgramType = NiGPUProgram::PROGRAM_VERTEX_CLIPPING_PLANES;
    assert(!NiDX9FragmentShader_BindGPUProgram(1, vertex.object, &id));
    assert(!pass->m_spVertexShader.m_pObject);
    for (int repeat = 0; repeat < 2; ++repeat)
    {
        assert(NiDX9FragmentShader_BindGPUProgram(0, vertex.object, &id));
        assert(NiDX9FragmentShader_BindGPUProgram(0, pixel.object, &id));
        assert(NiDX9FragmentShader_BindGPUProgram(0, replacement.object, &id));
        assert(pass->m_spVertexShader.m_pObject == vertex.object && vertex.object->m_uiRefCount == 2);
        assert(pass->m_spPixelShader.m_pObject == pixel.object && pixel.object->m_uiRefCount == 2);
        assert(id == 42 && replacement.object->m_uiRefCount == 1);
        pass->SetVertexConstantMap(first.object);
        pass->SetPixelConstantMap(first.object);
        assert(first.object->m_uiRefCount == 3);
    }
    replacement.object->m_eProgramType = NiGPUProgram::PROGRAM_VERTEX;
    assert(NiDX9FragmentShader_BindGPUProgram(0, replacement.object, nullptr));
    assert(vertex.object->m_uiRefCount == 1 && replacement.object->m_uiRefCount == 2);
    pass->SetVertexConstantMap(second.object);
    assert(first.object->m_uiRefCount == 2 && second.object->m_uiRefCount == 2);
    pass->SetPixelConstantMap(nullptr);
    assert(first.object->m_uiRefCount == 1 && !pass->m_spPixelConstantMap.m_pObject);
    assert(pass->m_spVertexConstantMap.m_pObject == second.object);
    DAT_0126f74c = nullptr;
    ReleasePass(pass);
    assert(pool.available == 8);
}

// Exercise the production water loader with real pass/texture pools. Only
// supply held program handles; no graphics device or disk cache is required.
struct WaterShader
{
    NiPointer<NiD3DPass> spRenderPass[74];
    struct Vertex { NiD3DVertexShader* m_pObject; } m_spVertexShader1, m_spVertexShader2, m_spVertexShader3;
    struct Pixel { NiD3DPixelShader* m_pObject; } m_aspPixelShaders[38];
    bool LoadStagesAndPasses();
};

#include "water_pass.inl"

static void CheckWaterPasses(unsigned samplers)
{
    BSStageState::InitializeSamplers(D3DPTFILTERCAPS_MINFANISOTROPIC, D3DPTEXTURECAPS_MIPMAP);
    NiD3DRenderStateGroup_InitializePools();
    NiD3DTextureStageGroup_InitializePools();
    CreateStagePool();
    fnv_00e80150::NiD3DPass_InitializePools();
    NiD3DPass_SetMaxTextureBlendStages(4);
    NiD3DPass_SetMaxSamplers(samplers);
    const unsigned retained = samplers < 5 ? samplers : 5;
    HeldResource<NiD3DVertexShader> vs[3];
    HeldResource<NiD3DPixelShader> ps[38], replacement;
    {
        WaterShader shader;
        shader.m_spVertexShader1.m_pObject = vs[0].object;
        shader.m_spVertexShader2.m_pObject = vs[1].object;
        shader.m_spVertexShader3.m_pObject = vs[2].object;
        for (unsigned p = 0; p < 38; ++p)
            shader.m_aspPixelShaders[p].m_pObject = ps[p].object;
        for (auto& mask : WaterPassState::pixelMasks)
            mask = 0x76543210;
        assert(shader.LoadStagesAndPasses());
        unsigned stateCount = 0;
        for (unsigned i = 0; i < 74; ++i)
        {
            auto* pass = shader.spRenderPass[i].m_pObject;
            assert(pass && pass->m_uiRefCount == 1 && pass->m_uiCurrentStage == retained);
            assert(pass->m_uiStageCount == retained && pass->m_kStages.m_usESize == retained);
            for (unsigned s = 0; s < retained; ++s)
            {
                auto* stage = pass->m_kStages.m_pBase[s].m_pObject;
                assert(stage->m_uiStage == s && stage->m_uiRefCount == 1 && stage->unk00 == 1);
                auto& sam = stage->m_pTextureState->currentSamplers;
                unsigned address = s == 2 || s == 3 ? D3DTADDRESS_WRAP : D3DTADDRESS_CLAMP;
                assert(sam.count == 5 && sam.values[0] == address && sam.values[1] == address);
                assert(sam.values[2] == BSStageState::filters[1].magFilter);
                assert(sam.values[3] == BSStageState::filters[1].minFilter);
                assert(sam.values[4] == BSStageState::filters[1].mipFilter);
            }
            auto& group = *pass->m_pkRenderStateGroup;
            unsigned checked = 0;
            auto verify = [&](unsigned key, unsigned value) {
                bool saved = false;
                auto* entry = group.FindRenderStateEntry(key, saved);
                assert(entry && saved && entry->value == value);
                ++checked;
            };
            verify(15, 1);
            verify(24, 0);
            verify(25, 5);
            if (i != 33)
            {
                verify(27, 1);
                verify(19, 5);
                verify(20, (i == 36 || i == 37 || i >= 72) ? 2 : 6);
            }
            if (i == 35 || i == 71)
            {
                verify(168, 0);
                verify(14, 0);
                verify(52, 1);
                verify(56, 3);
                verify(57, 255);
                verify(55, 3);
                verify(58, 0);
            }
            else if (i <= 28 || (38 <= i && i <= 66) || i == 36 || i == 72)
            {
                verify(52, 1);
                if (i <= 16 || (38 <= i && i <= 54) || i == 36 || i == 72)
                {
                    verify(56, 6);
                    verify(57, 1);
                    verify(58, 1);
                    verify(55, 1);
                }
            }
            assert(checked == group.savedCount && !group.ordinaryCount);
            stateCount += checked;
            const unsigned vertex = (i == 36 || i == 37 || i >= 72) ? 2 :
                                    ((38 <= i && i <= 62) || i == 71) ? 1 : 0;
            assert(pass->m_spVertexShader.m_pObject == vs[vertex].object);
            const unsigned pixel = i < 38 ? i : i - (i >= 71 ? 36 : 38);
            assert(pass->m_spPixelShader.m_pObject == ps[pixel].object);
            const unsigned mask = pixel == 29 ? 0x76543210 : pixel == 35 ? 0 :
                                  pixel >= 36 ? 0x4e : pixel >= 33 ? 0x2e :
                                  pixel == 28 || pixel % 17 >= 12 ? 0x0e :
                                  0x3e - (pixel % 17 / 4) * 0x10;
            assert(WaterPassState::pixelMasks[i] == mask);
        }
        assert(stateCount == 659);
        auto* first = shader.spRenderPass[0].m_pObject;
        auto* stage = first->m_kStages.m_pBase[0].m_pObject;
        auto available = DAT_0126f72c->available;
        auto stageAvailable = DAT_0126f6cc->available;
        first->m_pkRenderStateGroup->SetRenderState(15, 0, true);
        assert(ps[0].object->m_uiRefCount == 3);
        shader.m_aspPixelShaders[0].m_pObject = replacement.object;
        WaterPassState::pixelMasks[0] = 0;
        assert(shader.LoadStagesAndPasses());
        assert(ps[0].object->m_uiRefCount == 1 && replacement.object->m_uiRefCount == 3);
        assert(shader.spRenderPass[0].m_pObject == first && first->m_kStages.m_pBase[0].m_pObject == stage);
        assert(DAT_0126f72c->available == available && DAT_0126f6cc->available == stageAvailable);
        bool saved = false;
        assert(!first->m_pkRenderStateGroup->FindRenderStateEntry(15, saved)->value && saved);
        assert(WaterPassState::pixelMasks[0] == 0x3e);
    }
    assert(DAT_0126f72c->available == 120);
    assert(DAT_0126f6cc->available == (retained == 5 ? 504u : 248u));
    ClearSpawnedObject();
    DestroyStagePool();
    NiD3DTextureStageGroup_ShutdownPools();
    NiD3DRenderStateGroup_ShutdownPools();
}

static void CheckPool(unsigned blendStages)
{
    RecordingDevice gpu;
    FnvStartup::DX9RenderState state(gpu);
    NiDX9Renderer renderer{&gpu, &state};
    DAT_0126f714 = BSStageState::groupRenderer = &state;
    NiD3DTextureStage_SetD3DRenderer(&renderer);
    NiD3DPass_SetD3DRenderer(reinterpret_cast<GraphicsRenderer*>(&renderer));
    assert(gpu.references == 3);

    NiD3DRenderStateGroup_InitializePools();
    NiD3DTextureStageGroup_InitializePools();
    CreateStagePool();
    fnv_00e80150::NiD3DPass_InitializePools();
    auto& pool = *DAT_0126f72c;
    assert(!pool.blocks && !pool.available && pool.growth == 8);
    NiD3DPass_SetMaxTextureBlendStages(blendStages);
    NiD3DPass_SetMaxSamplers(5);

    {
        NiD3DPass pass;
        CheckStageArray(pass);
        StageSet shadow{};
        shadow.m_kStages.m_usGrowBy = 4;
        shadow.m_kStages.SetSize(blendStages);
        assert(shadow.NiD3DPass_SetStage(5, nullptr) == 1);
        CheckStageArray(shadow);
    }

    CheckFragment();
    NiD3DPass* slots[56]{};
    for (unsigned i = 0; i < 56; ++i)
    {
        NiD3DPass::CreateD3DPass(slots[i]);
        auto& pass = *slots[i];
        assert(pass.m_uiRefCount == 1 && pass.m_bRendererOwned && pass.m_pkRenderStateGroup);
        assert(pass.m_kStages.m_usMaxSize == blendStages && pass.m_kStages.m_usGrowBy == 4);
        assert(!pass.m_kStages.m_usSize && !pass.m_kStages.m_usESize);
        for (unsigned j = 0; j < blendStages; ++j)
            assert(!pass.m_kStages.m_pBase[j].m_pObject);
        for (unsigned j = 0; j < i; ++j)
            assert(&pass != slots[j] && pass.m_pkRenderStateGroup != slots[j]->m_pkRenderStateGroup);
    }
    assert(!pool.available && pool.growth == 64);
    assert(pool.blocks->count == 32 && pool.blocks->next->count == 16 && pool.blocks->next->next->count == 8);

    // Two slots own the same stage. Return it only after both references drop.
    auto* first = slots[1];
    first->m_pcPixelShaderTarget = static_cast<char*>(_NiMalloc_00aa1070(14));
    first->m_pcVertexShaderEntryPoint = static_cast<char*>(_NiMalloc_00aa1070(20));
    assert(first->m_pcPixelShaderTarget && first->m_pcVertexShaderEntryPoint);
    first->m_pkRenderStateGroup->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE, false);
    StageReturn* stage = nullptr;
    AssignStageFromPool(stage);
    assert(stage && stage->m_uiRefCount == 1);
    stage->m_bEnableState = false;
    first->NiD3DPass_SetStage(0, stage);
    first->NiD3DPass_SetStage(1, stage);
    stage->DecRefCount();
    assert(stage->m_uiRefCount == 2 && first->m_kStages.m_usESize == 2);
    CheckSetup(*first, gpu, blendStages);
    ReleasePass(slots[1]);
    assert(pool.available == 1 && DAT_0126f718->available == 1 && DAT_0126f6cc->available == 8);
    assert(!first->m_kStages.m_usSize && !first->m_kStages.m_usESize && !first->m_pkRenderStateGroup);
    assert(!first->m_kStages.m_pBase[0].m_pObject && !first->m_kStages.m_pBase[1].m_pObject);
    assert(!first->m_pcPixelShaderTarget && !first->m_pcVertexShaderEntryPoint && !first->m_bSoftwareVP);
    assert(!first->m_uiCurrentStage && !first->m_uiStageCount && !first->m_uiTexturesPerPass);
    assert(!stage->m_uiRefCount);

    pool.Put(first);
    assert(pool.available == 1);
    auto* replaced = slots[0];
    NiD3DPass::CreateD3DPass(slots[0]);
    assert(slots[0] == first && slots[0]->m_uiRefCount == 1 && pool.available == 1);
    NiD3DPass::CreateD3DPass(slots[1]);
    assert(slots[1] == replaced && !pool.available);
    for (auto& slot : slots)
        ReleasePass(slot);
    assert(pool.available == 56 && DAT_0126f718->available == 56);

    auto* separate = new NiD3DPass;
    assert(!separate->m_bRendererOwned);
    separate->DestroyPass();
    assert(pool.available == 56);

    // A live pass at shutdown must release its group before the state pools go.
    NiD3DPass::CreateD3DPass(slots[0]);
    ClearSpawnedObject();
    assert(!DAT_0126f72c && DAT_0126f718->available == 56);
    ClearSpawnedObject();
    DestroyStagePool();
    NiD3DTextureStageGroup_ShutdownPools();
    NiD3DRenderStateGroup_ShutdownPools();

    NiD3DTextureStage_SetD3DRenderer(nullptr);
    NiD3DPass_SetD3DRenderer(nullptr);
    DAT_0126f714 = BSStageState::groupRenderer = nullptr;
    assert(gpu.references == 1);
}

int main()
{
    assert(FnvMemory::Initialize());
    BSStageState::InitializeTables();
    CheckNoLightingPasses();
    CheckWaterPasses(2);
    CheckWaterPasses(8);
    for (unsigned stages = 2; stages <= 4; ++stages)
        CheckPool(stages);
    std::puts("PASS Win32 D3D pass pool: 74 water passes at 2 and 8 samplers, 30 NoLighting slots, "
              "3 x 56 passes, both stage setters, "
              "11 fragment blend modes, programs and maps, sparse arrays, shared stages, setup, replacement, shutdown.");
}
