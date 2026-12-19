// Exercise stage submission and the native cache without a window, driver or GPU.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Win32 with active checks required
#endif
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <d3d9.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include "BSShaderStage.h"

enum Event { Stage, Sampler, Render, Texture, Matrix, Lookup, Retain, Drop };
struct Call { Event event; unsigned stage, key, value; };
static Call calls[32];
static unsigned count;
static const D3DMATRIX* submitted;
static IDirect3DBaseTexture9* bound;

static HRESULT Record(Event event, unsigned stage = 0, unsigned key = 0, unsigned value = 0)
{
    assert(count < 32);
    calls[count++] = {event, stage, key, value};
    return S_OK;
}

class RecordingDevice
{
public:
    unsigned identity = 0, references = 1;
    ULONG AddRef()
    {
        assert(references);
        Record(Retain, identity);
        return ++references;
    }
    ULONG Release()
    {
        assert(references);
        Record(Drop, identity);
        return --references;
    }
    bool failSource = false;
    HRESULT SetRenderState(D3DRENDERSTATETYPE key, DWORD value)
    {
        Record(Render, 0, key, value);
        return failSource && key == D3DRS_SRCBLEND ? E_FAIL : S_OK;
    }
    HRESULT SetTextureStageState(unsigned stage, D3DTEXTURESTAGESTATETYPE key, DWORD value)
    { return Record(Stage, stage, key, value); }
    HRESULT SetSamplerState(unsigned stage, D3DSAMPLERSTATETYPE key, DWORD value)
    { return Record(Sampler, stage, key, value); }
    HRESULT SetTransform(D3DTRANSFORMSTATETYPE slot, const D3DMATRIX* data)
    {
        submitted = data;
        return Record(Matrix, slot);
    }
    HRESULT SetTexture(unsigned stage, IDirect3DBaseTexture9* data)
    {
        bound = data;
        return Record(Texture, stage);
    }
};

// Keep DX9RenderState's cache and key checks. Only its borrowed device changes.
#define IDirect3DDevice9 RecordingDevice
#include "fnv_dx9_render_state.h"
#undef IDirect3DDevice9

class NiDX9Renderer
{
public:
    float data[0x2a0]{}; // Renderer matrix at word 0x290 for calculated transforms.
    RecordingDevice* pD3DDevice = nullptr;
    FnvStartup::DX9RenderState* pRenderState = nullptr;
    unsigned flags = 0;
    unsigned GetFlags() const { return flags; }
};

class NiTexture
{
public:
    bool mips = true, npot = false, available = true;
};

namespace BSStageState
{
    unsigned maxBlendStages = 2, maxAnisotropy = 8;
    void* textures[16]{};
    static RecordingDevice* device;
    static NiDX9Renderer* renderer;
    static D3DMATRIX transform{};
    static FnvStartup::DX9RenderState* renderState;
    FnvStartup::DX9RenderState* groupRenderer;

    IDirect3DBaseTexture9* GetTextureData(NiDX9Renderer& owner, NiTexture& texture,
                                         bool& mipmaps, bool& npot)
    {
        assert(&owner == renderer);
        Record(Lookup);
        mipmaps = texture.mips;
        npot = texture.npot;
        // Opaque identity only, never dereferenced.
        return texture.available ? reinterpret_cast<IDirect3DBaseTexture9*>(&texture) : nullptr;
    }
}

// These stack-only stages borrow all fixture resources.
BeamStage::~BeamStage() = default;
#define IDirect3DDevice9 RecordingDevice
#include "texture_stage_apply.inl"
#undef IDirect3DDevice9

static void Expect(unsigned i, Event event, unsigned stage = 0, unsigned key = 0, unsigned value = 0)
{
    assert(i < count);
    const auto& c = calls[i];
    assert(c.event == event && c.stage == stage && c.key == key && c.value == value);
}

static void CheckDeviceSwitch()
{
    using namespace BSStageState;
    RecordingDevice a, b;
    a.identity = 1;
    b.identity = 2;
    FnvStartup::DX9RenderState firstCache(a), secondCache(b);
    NiDX9Renderer first, second;
    first.pD3DDevice = &a;
    first.pRenderState = &firstCache;
    second.pD3DDevice = &b;
    second.pRenderState = &secondCache;

    NiD3DTextureStage_SetD3DRenderer(&first);
    assert(renderer == &first && device == &a && renderState == &firstCache);
    assert(a.references == 2 && b.references == 1);
    Expect(0, Retain, 1);
    for (auto& slot : textures)
        slot = &a;
    NiD3DTextureStage_SetD3DRenderer(&second);
    Expect(1, Drop, 1);
    Expect(2, Retain, 2);
    assert(a.references == 1 && b.references == 2);
    assert(renderer == &second && device == &b && renderState == &secondCache);
    for (auto& slot : textures)
    {
        assert(!slot);
        slot = &b;
    }
    NiD3DTextureStage_SetD3DRenderer(nullptr);
    Expect(3, Drop, 2);
    assert(!renderer && !device && !renderState);
    for (auto* slot : textures)
        assert(!slot);
    NiD3DTextureStage_SetD3DRenderer(nullptr);
    assert(a.references == 1 && b.references == 1 && count == 4);
    count = 0;
}

static void CheckSamplerTables()
{
    using namespace BSStageState;
    BeamTextureState state{};
    BeamStage stage{};
    stage.m_pTextureState = &state;
    // Reinitializing in descending order tests turning each capability off.
    for (int bits = 7; bits >= 0; --bits)
    {
        const bool min = bits & 1, mag = bits & 2, projected = bits & 4;
        const unsigned filterCaps = D3DPTFILTERCAPS_MINFLINEAR |
            (min ? D3DPTFILTERCAPS_MINFANISOTROPIC : 0) |
            (mag ? D3DPTFILTERCAPS_MAGFANISOTROPIC : 0);
        InitializeSamplers(filterCaps, D3DPTEXTURECAPS_MIPMAP |
                           (projected ? D3DPTEXTURECAPS_PROJECTED : 0));
        assert(DAT_0126f0d1 == min && DAT_0126f0d2 == mag);
        const unsigned transformFlags = projected ? (D3DTTFF_COUNT3 | D3DTTFF_PROJECTED) : D3DTTFF_COUNT2;
        assert(DAT_0126f0e4 == transformFlags);

        for (unsigned pair = 0; pair < 4; ++pair)
        {
            const unsigned u = pair & 2 ? D3DTADDRESS_WRAP : D3DTADDRESS_CLAMP;
            const unsigned v = pair & 1 ? D3DTADDRESS_WRAP : D3DTADDRESS_CLAMP;
            assert(addresses[pair].u == u && addresses[pair].v == v);
            stage.ApplyPairToState(pair);
            assert(state.currentSamplers.values[0] == u && state.currentSamplers.values[1] == v);
        }
        // PC table 0x0126f050 is min/mag/mip, but compact slots 2/3/4 are mag/min/mip.
        const Filter expected[] = {
            {1, 1, 0}, {2, 2, 0}, {2, 2, 2}, {1, 1, 1},
            {1, 1, 2}, {2, 2, 1}, {min ? 3u : 2u, mag ? 3u : 2u, 2}, {3, 2, 0}
        };
        for (unsigned mode = 0; mode < 8; ++mode)
        {
            const auto& entry = expected[mode];
            assert(filters[mode].minFilter == entry.minFilter && filters[mode].magFilter == entry.magFilter);
            assert(filters[mode].mipFilter == entry.mipFilter);
            stage.NiD3DTextureStage_SetFilterMode(mode);
            assert(stage.unk00 == mode && state.currentSamplers.count == 5);
            assert(!state.savedSamplers.count && !state.flaggedCount);
            assert(state.currentSamplers.values[2] == entry.magFilter);
            assert(state.currentSamplers.values[3] == entry.minFilter);
            assert(state.currentSamplers.values[4] == entry.mipFilter);
        }
    }
}

#ifdef INJECT_GROUP_FAILURE
static unsigned attempts;
int BeamTextureState::Apply(unsigned stage)
{
    assert(stage == 1 && BSStageState::textures[stage] != nullptr);
    return ++attempts == 1 ? -1 : 0;
}
#else
static void CheckSlots(BeamStage& stage, BeamTextureState& group)
{
    using namespace BSStageState;
    int value = -1;
    bool saved = true;
    assert(!group.GetSlotValue(-1, &value, &saved));
    assert(!group.GetSlotValue(33, &value, &saved));
    assert(!group.GetSlotValue(24, &value, &saved));
    assert(value == -1 && saved && stage.GetTexCoordIndex() == 1);
    group.SetStageValue(24, 9, true);
    assert(group.GetSlotValue(24, &value, &saved) && value == 9 && saved);
    group.SetStageValue(24, 7, false);
    assert(group.GetSlotValue(24, &value, &saved) && value == 7 && !saved);

    // Key 11 is not in the PC's compact eight-key mapping. Temporarily
    // provide a valid lookup to exercise the non-fallback return path too.
    assert(stageIndex[11] == 0xffff);
    stageIndex[11] = stageIndex[24];
    assert(stage.GetTexCoordIndex() == 7);
    InitializeTables();
    group.ClearStageStates();
}

static void CheckCache(BeamStage& stage, BeamTextureState& group, NiTexture& texture)
{
    using namespace BSStageState;
    group.SetStageValue(1, D3DTOP_SELECTARG1, true);
    group.NiD3DTextureStageGroup_SetSamplerState(5, D3DTEXF_LINEAR, 0, false);
    stage.unk00 = 6;
    assert(stage.ApplyRenderStateChanges(false) && count == 7);
    Expect(0, Stage, 1, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    Expect(1, Sampler, 1, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    Expect(2, Stage, 1, D3DTSS_TEXCOORDINDEX, 1);
    Expect(3, Lookup);
    Expect(4, Texture, 1);
    Expect(5, Stage, 1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
    Expect(6, Sampler, 1, D3DSAMP_MAXANISOTROPY, 8);
    assert(textures[1] == &texture && static_cast<void*>(bound) == &texture);
    count = 0;
    assert(stage.ApplyRenderStateChanges(false) && count == 0);
    assert(stage.ApplyRenderStateChanges(true) && count == 3);
    Expect(0, Lookup);
    Expect(1, Texture, 1);
    Expect(2, Sampler, 1, D3DSAMP_MAXANISOTROPY, 8);

    count = 0;
    stage.m_pkTexture = nullptr;
    assert(stage.ApplyRenderStateChanges(false) && count == 2);
    Expect(0, Texture, 1);
    Expect(1, Sampler, 1, D3DSAMP_MAXANISOTROPY, 8);
    assert(!bound && !textures[1]);
    count = 0;
    stage.unk00 = 0;
    stage.m_pkTexture = &texture;
    texture.available = false;
    texture.npot = true;
    texture.mips = false;
    assert(stage.ApplyRenderStateChanges(false) && count == 2 && !bound);
    Expect(0, Lookup);
    Expect(1, Texture, 1);
    count = 0;
    texture.available = true;
    assert(stage.ApplyRenderStateChanges(false) && count == 0);
    assert(stage.ApplyRenderStateChanges(true) && count == 3);
    Expect(2, Sampler, 1, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
    count = 0;
    renderer->flags = 12;
    stage.SendDeviceCommands(true);
    renderer->flags = 4;
    stage.SendDeviceCommands(false);
    assert(count == 0);
    stage.ApplyPassState();
    assert(count == 20);
    Expect(2, Sampler, 1, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    Expect(3, Sampler, 1, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    for (unsigned i = 0; i != 8; ++i)
    {
        Expect(4 + 2 * i, Render, 0, D3DRS_WRAP0 + i);
        Expect(5 + 2 * i, Render, 0, D3DRS_WRAP8 + i);
    }
    count = 0;
    texture.npot = false;
    texture.mips = true;
}

static void CheckTransforms(BeamStage& stage)
{
    using namespace BSStageState;
    BeamStageConstantRef constant{};
    float indirect[16]{};
    constant.transform = indirect;
    stage.m_pConstant = &constant;
    stage.m_byte5e = 1;
    stage.m_uiState = 3; // When the mode is zero any operation bits are ignored.
    stage.BindTexture();
    Expect(0, Matrix, D3DTS_TEXTURE1);
    assert(static_cast<const void*>(submitted) == stage.m_transform);
    stage.m_uiState = 0x10000000;
    stage.BindTexture();
    Expect(1, Matrix, D3DTS_TEXTURE1);
    assert(static_cast<const void*>(submitted) == indirect);
    stage.m_uiState = 0x20000000;
    stage.BindTexture();
    Expect(2, Matrix, D3DTS_TEXTURE1);
    assert(static_cast<const void*>(submitted) == stage.m_transform);
    renderer->data[0x290] = renderer->data[0x295] = renderer->data[0x29a] = 1.f;
    indirect[0] = 2.f;
    stage.m_transform[0] = 7.f;
    stage.m_uiState = 0x10000001;
    stage.BindTexture();
    assert(submitted == &transform && submitted->_11 == 2.f);
    stage.m_uiState = 0x20000001;
    stage.BindTexture();
    assert(submitted == &transform && submitted->_11 == 7.f);
    assert(count == 5);
    stage.m_uiState = 0x20000fff;
    stage.BindTexture();
    stage.m_uiState = 0x30000000;
    stage.BindTexture();
    assert(count == 5);
    count = 0;
    stage.m_uiState = 0;
    stage.m_pConstant = nullptr;
}

static void CheckStageLimits(BeamStage& stage)
{
    using namespace BSStageState;
    // Samplers remain active outside the two fixed-function blend stages.
    stage.m_uiStage = maxBlendStages;
    assert(stage.ApplyRenderStateChanges(false) && count == 3);
    Expect(0, Sampler, 2, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    Expect(1, Lookup);
    Expect(2, Texture, 2);
    count = 0;
    stage.m_uiStage = 15;
    assert(stage.ApplyRenderStateChanges(false) && count == 3);
    Expect(0, Sampler, 15, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    Expect(1, Lookup);
    Expect(2, Texture, 15);
    count = 0;
    void* previous[16];
    std::memcpy(previous, textures, sizeof(previous));
    stage.m_uiStage = 16;
    assert(!stage.ApplyRenderStateChanges(true));
    stage.m_uiStage = ~0u;
    assert(!stage.ApplyRenderStateChanges(false));
    assert(!count && !std::memcmp(previous, textures, sizeof(previous)));
}
#endif

static void CheckBlend()
{
    RecordingDevice cpu;
    FnvStartup::DX9RenderState cache(cpu);
    cache.SetBlend(1, 2);
    Expect(0, Render, 0, D3DRS_SRCBLEND, 1);
    Expect(1, Render, 0, D3DRS_DESTBLEND, 2);
    assert(cache.SetState(D3DRS_SRCBLEND, 3, true, true) == S_OK);
    cache.SetBlend(4, 2);
    Expect(3, Render, 0, D3DRS_SRCBLEND, 4);
    assert(cache.SetState(D3DRS_SRCBLEND, 5) == S_FALSE);
    cache.SetBlend(4, 6);
    Expect(4, Render, 0, D3DRS_DESTBLEND, 6);
    assert(cache.RestoreState(D3DRS_SRCBLEND) == S_OK);
    Expect(5, Render, 0, D3DRS_SRCBLEND, 1);
    cpu.failSource = true;
    cache.SetBlend(5, 7);
    Expect(6, Render, 0, D3DRS_SRCBLEND, 5);
    Expect(7, Render, 0, D3DRS_DESTBLEND, 7);
    cache.SetBlend(5, 7);
    DWORD value;
    assert(count == 8 && cache.ReadState(D3DRS_SRCBLEND, value) && value == 5);
    count = 0;
}

int main()
{
    CheckBlend();
    using namespace BSStageState;
    InitializeTables();
    CheckSamplerTables();
    CheckDeviceSwitch();
    std::puts("Win32: eight device caps cases, sampler pair/filter slots, renderer references and cache reset passed");
    RecordingDevice cpu;
    NiDX9Renderer owner;
    FnvStartup::DX9RenderState cache(cpu);
    device = &cpu;
    renderer = &owner;
    renderState = groupRenderer = &cache;
    BeamStage stage{};
    BeamTextureState group{};
    NiTexture texture;
    stage.m_uiStage = 1;
    stage.m_pTextureState = &group;
    stage.m_pkTexture = &texture;
#ifdef INJECT_GROUP_FAILURE
    assert(!stage.ApplyRenderStateChanges(false) && attempts == 1 && !count);
    assert(textures[1] == &texture);
    assert(stage.ApplyRenderStateChanges(false) && attempts == 1 && !count);
    assert(stage.ApplyRenderStateChanges(true) && attempts == 2 && count == 4);
    Expect(0, Stage, 1, D3DTSS_TEXCOORDINDEX, 1);
    Expect(1, Lookup);
    Expect(2, Texture, 1);
    Expect(3, Stage, 1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
    std::puts("Win32: injected group error, cached skip and forced recovery passed");
#else
    CheckSlots(stage, group);
    CheckCache(stage, group, texture);
    CheckTransforms(stage);
    CheckStageLimits(stage);
    std::puts("Win32: native cache, stage ordering, flags, transforms and limits passed");
#endif
}
