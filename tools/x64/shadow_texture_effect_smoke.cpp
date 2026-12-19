// The effect pass, sampler writes and DX9 cache are production code. Supply
// only the data it consumes and record its outgoing geometry/device calls.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Win32 with active checks required
#endif
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <d3d9.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiPointer.h"
#include "_D3DXMACRO.h"
#include "BSShaderStage.h"
#include "fnv_dx9_render_state_bridge.h"

struct Write { D3DRENDERSTATETYPE id; DWORD value; };
struct Recorder {
    Write calls[8]{};
    unsigned count = 0;
    HRESULT SetRenderState(D3DRENDERSTATETYPE id, DWORD value)
    {
        assert(count < 8);
        calls[count++] = {id, value};
        return S_OK;
    }
    HRESULT SetTextureStageState(unsigned, D3DTEXTURESTAGESTATETYPE, DWORD) { std::abort(); }
    HRESULT SetSamplerState(unsigned, D3DSAMPLERSTATETYPE, DWORD) { std::abort(); }
};
#define IDirect3DDevice9 Recorder
#include "fnv_dx9_render_state.h"
#undef IDirect3DDevice9

FnvStartup::DX9RenderState* DAT_0126f714;
static bool DAT_0126f0d1, DAT_0126f0d2;
static unsigned DAT_0126f0e4;
namespace BSStageState {
    Filter filters[8];
    Address addresses[4];
    unsigned maxBlendStages = 2;
    void SetGroupStage(unsigned, unsigned, unsigned) { std::abort(); }
    void SetGroupSampler(unsigned, unsigned, unsigned) { std::abort(); }
}
BeamStage::~BeamStage() = default; // Test stages and groups have automatic storage.
struct NiGeometry {};
class NiTexture {};
template <class T> struct Handle { T* m_pObject = nullptr; };
static Handle<NiTexture> DAT_011f9510, DAT_011f9518, DAT_011f952c;
struct BSShaderProperty {
    enum { TEXTYPE_NORMAL = 1 };
    struct ShaderPassEntry { unsigned short m_usShaderPassType; };
};
struct BSShaderPPLightingProperty {
    struct TextureEffectData { unsigned char data[0x6c]; NiTexture* spTexture; };
    Handle<TextureEffectData> spTexEffectData;
    Handle<NiTexture>* spTextures[2]{};
    unsigned ulFlags[2]{};
    unsigned clampReads = 0;
    virtual int GetClampNI() { return 1 + (clampReads++ & 1); }
};
struct Referenced {
    unsigned refs = 0;
    void IncRefCount() { ++refs; }
    void DecRefCount() { assert(refs); --refs; }
};
struct NiD3DVertexShader : Referenced {};
struct NiD3DPixelShader : Referenced {};
struct NiD3DPass : Referenced {
    struct { Handle<BeamStage> m_pBase[2]; } m_kStages;
    unsigned m_uiStageCount = 0, writes = 0;
    NiPointer<NiD3DVertexShader> m_spVertexShader;
    NiPointer<NiD3DPixelShader> m_spPixelShader;
    unsigned GetStageCount() const;
    void SetVertexShader(NiD3DVertexShader*);
    void SetPixelShader(NiD3DPixelShader*);
    void SetRenderState(unsigned id, unsigned value, bool save)
    {
        static constexpr unsigned ids[]{27,19,20,171,15,7,23,14};
        static constexpr unsigned values[]{1,5,6,1,0,1,3,0};
        assert(save && id == ids[writes % 8] && value == values[writes % 8]);
        ++writes;
    }
    void AppendStage(BeamStage* stage)
    {
        assert(m_uiStageCount < 2 && stage->m_uiStage == m_uiStageCount);
        static_cast<StageReturn*>(stage)->IncRefCount();
        m_kStages.m_pBase[m_uiStageCount++].m_pObject = stage;
    }
};
// Record handoffs from the preset without starting a renderer or a stage pool.
StageReturn::StageReturn() : BeamStage{} {}
static StageReturn pool[4];
static unsigned acquired, released;
void StageReturn::ReturnToPool() { ++released; }
void AssignStageFromPool(StageReturn*& output)
{
    assert(acquired < 4);
    if (output) output->DecRefCount();
    output = &pool[acquired++];
    output->IncRefCount();
}
void ConfigureBeamStage(BeamStage* stage, unsigned index, unsigned address,
                        unsigned mipFilter, bool anisotropic)
{
    assert(index < 2 && address == 1 && mipFilter == 2 && anisotropic);
    stage->m_uiStage = index;
}
static NiD3DPass* DAT_0126f74c;
static NiD3DPass previous;
namespace BSBatchPass {
    NiPointer<NiD3DPass> shadowPasses[759];
    unsigned vertexEnable[759], pixelEnable[759];
}

struct V4 { float f[4]; };
struct NiColor { float r, g, b; };
struct BSFogProperty {
    NiColor color;
    float nearDepth, fEndDistance, density;
};
static unsigned char DAT_011f91c4 = 3;
static V4 DAT_011fd8f4, DAT_011fd904, DAT_011fd924, DAT_011fd934;
static float DAT_011fd85c, DAT_011fd860, DAT_011fd914, DAT_011fd918;
static unsigned fogReads;
static BSFogProperty fogFixture{{.25f, .5f, .75f}, 5, 14, .125f};
static BSFogProperty* BSShaderManager_GetFogProperty(int node)
{
    assert(node == 3);
    ++fogReads;
    return &fogFixture;
}
// Record the compiler inputs; no graphics device or shader cache is opened.
static NiD3DVertexShader vsObjects[156];
static NiD3DPixelShader psObjects[208];
static unsigned vsCalls, psCalls;
static int fnv_particle_shader_renderer_level;
static unsigned DAT_011f91bc, DAT_011f91b0;
static float shaderToneA = 1, shaderToneB = 2;
static void VerifyDefines(const _D3DXMACRO* definitions)
{
    for (unsigned i = 0; i <= 9; ++i) {
        if (!definitions[i].Name) {
            assert(!definitions[i + 1].Name);
            return;
        }
    }
    std::abort();
}
struct BSShader {
    static void GetShaderPath(const char* source, char* output)
    {
        assert(source && *source && !strcpy_s(output, 260, source));
    }
    static NiD3DVertexShader* CompileVertexShader(const char* path, const _D3DXMACRO* macros,
                                                 const char* profile, const char* name)
    {
        assert(!std::strcmp(profile, "vs_2_0"));
        VerifyDefines(macros);
        const bool second = name[3] == '2', skinned = name[4] == 'S';
        const int index = std::atoi(name + (skinned ? 5 : 4));
        assert(index >= 0 && index < (second ? 103 : skinned ? 22 : 31));
        if (second && (index == 87 || index == 88)) {
            assert(!std::strcmp(path, "lighting\\1x\\v\\texEffect.v.hlsl"));
            assert(index == 87 ? !macros[0].Name : !std::strcmp(macros[0].Name, "SKIN"));
        }
        ++vsCalls;
        return &vsObjects[index + (second ? 53 : skinned ? 31 : 0)];
    }
    static NiD3DPixelShader* CompilePixelShader(const char* path, const _D3DXMACRO* macros,
                                               const char* profile, const char* name)
    {
        assert(!std::strcmp(profile, "ps_2_0"));
        VerifyDefines(macros);
        const bool second = name[3] == '2';
        const int index = std::atoi(name + 4);
        assert(index >= 0 && index < (second ? 160 : 48));
        if (second && index == 89) {
            assert(!std::strcmp(path, "lighting\\1x\\p\\texEffect.p.hlsl"));
            assert(!std::strcmp(macros[0].Name, "HQ") && !macros[1].Name);
        }
        if (second && ((index >= 70 && index <= 73) || index == 152))
            assert(std::strstr(name, "s2.pso"));
        if (second && (index == 152 || index == 153)) {
            assert(!std::strcmp(macros[1].Definition, "-0.6"));
            assert(!std::strcmp(macros[index == 152 ? 4 : 5].Definition, "2"));
        }
        ++psCalls;
        return &psObjects[index + (second ? 48 : 0)];
    }
    unsigned finishes = 0;
    virtual void ConfigureTextureStages()
    {
        assert(DAT_0126f74c == &previous);
        assert(DAT_011fd918 == 1);
        ++finishes;
    }
};
namespace BSBatchPass {
    void SetupTextureEffect(BSShader&, NiGeometry*, BSShaderPPLightingProperty*, BSShaderProperty::ShaderPassEntry*);
}
#include "shadow_texture_effect.inl"

static void CheckLoaders()
{
    using namespace BSBatchPass;
    B71 vertex;
    ShaderCompiler pixel;
    DAT_011f91bc = 4;
    DAT_011f91b0 = 2;
    for (int level : {1, 2, 5}) {
        fnv_particle_shader_renderer_level = level;
        vsCalls = psCalls = 0;
        NiD3DVertexShader priorVertex;
        NiD3DPixelShader priorPixel;
        shadowVertexShaders[1] = &priorVertex;       // empty SLS1 stays put
        shadowVertexShaders[53 + 57] = &priorVertex; // empty SLS2 clears
        shadowPixelShaders[46] = &priorPixel;
        shadowPixelShaders[48 + 25] = &priorPixel;
        vertex.ShadowLightShader_LoadVertexShaders();
        pixel.ShadowLightShader_LoadPixelShaders();
        assert(vsCalls == (level >= 2 ? 148u : 47u));
        assert(psCalls == (level == 1 ? 47u : level == 2 ? 197u : 203u));
        assert(priorVertex.refs == (level < 2 ? 2u : 1u) && priorPixel.refs == priorVertex.refs);
        assert(shadowVertexShaders[31].m_pObject == &vsObjects[31]);
        assert(shadowPixelShaders[207].m_pObject == (level >= 5 ? &psObjects[207] : nullptr));
        assert(shadowVertexShaders[140].m_pObject == (level >= 2 ? &vsObjects[140] : nullptr));
        assert(shadowVertexShaders[141].m_pObject == (level >= 2 ? &vsObjects[141] : nullptr));
        assert(shadowPixelShaders[137].m_pObject == (level >= 2 ? &psObjects[137] : nullptr));
        ClearShadowPrograms();
        assert(!priorVertex.refs && !priorPixel.refs);
        for (auto& shader : vsObjects) assert(!shader.refs);
        for (auto& shader : psObjects) assert(!shader.refs);
    }
}

static void CheckPresets()
{
    using namespace BSBatchPass;
    NiD3DPass passes[2];
    NiD3DVertexShader vertices[2], lastVertex;
    NiD3DPixelShader pixel, lastPixel;
    shadowVertexShaders[155] = &lastVertex;
    shadowPixelShaders[207] = &lastPixel;
    shadowPixelShaders[137] = &pixel;
    for (unsigned i = 0; i < 2; ++i) {
        shadowVertexShaders[140 + i] = &vertices[i];
        shadowPasses[592 + i] = &passes[i];
        vertexEnable[592 + i] = pixelEnable[592 + i] = ~0u;
    }
    for (unsigned cycle = 1; cycle <= 2; ++cycle) {
        ShadowLightShader_PresetTextureEffectPasses_2x();
        assert(acquired == 4 && !released && pixel.refs == 3);
        for (unsigned i = 0; i < 2; ++i) {
            const auto& pass = passes[i];
            assert(pass.refs == 1 && pass.GetStageCount() == 2 && pass.writes == cycle * 8);
            assert(pass.m_spPixelShader.m_pObject == &pixel);
            assert(pass.m_spVertexShader.m_pObject == &vertices[i] && vertices[i].refs == 2);
            assert(!vertexEnable[592 + i] && !pixelEnable[592 + i]);
        }
        for (auto& stage : pool) assert(stage.m_uiRefCount == 1);
    }
    ClearShadowPrograms();
    assert(!lastVertex.refs && !lastPixel.refs && pixel.refs == 2);
    for (unsigned i = 0; i < 2; ++i) {
        assert(vertices[i].refs == 1);
        auto& pass = passes[i];
        pass.m_spVertexShader = nullptr;
        pass.m_spPixelShader = nullptr;
        for (auto& slot : pass.m_kStages.m_pBase)
            static_cast<StageReturn*>(slot.m_pObject)->DecRefCount();
        shadowPasses[592 + i] = nullptr;
        assert(!vertices[i].refs && !pass.refs);
    }
    assert(!pixel.refs && released == 4);
}

int main()
{
    using namespace BSBatchPass;
    CheckLoaders();
    CheckPresets();
    BSStageState::InitializeTables();
    BSStageState::InitializeSamplers(0, 0);
    Recorder device;
    FnvStartup::DX9RenderState cache(device);
    DAT_0126f714 = &cache;
    NiD3DPass pass{};
    BeamStage stages[2]{};
    BeamTextureState groups[2]{};
    for (unsigned i = 0; i < 2; ++i) {
        stages[i].m_pTextureState = &groups[i];
        stages[i].m_uiRefCount = i + 3;
        pass.m_kStages.m_pBase[i].m_pObject = &stages[i];
    }
    BSShader shader;
    NiGeometry geometry;
    BSShaderPPLightingProperty property{};
    BSShaderProperty::ShaderPassEntry key{0x250};
    shadowPasses[0x250] = &pass;
    DAT_0126f74c = &previous;
    SetupTextureEffect(shader, &geometry, &property, nullptr);
    SetupTextureEffect(shader, &geometry, &property, &key);
    assert(!device.count && !shader.finishes && !fogReads && !property.clampReads);
    assert(DAT_0126f74c == &previous && !stages[0].m_pkTexture && !stages[1].m_pkTexture);

    NiTexture normal, effect, zOnly, normalFallback, glossFallback, effectFallback;
    DAT_011f9510.m_pObject = &normalFallback;
    DAT_011f9518.m_pObject = &glossFallback;
    DAT_011f952c.m_pObject = &effectFallback;
    Handle<NiTexture> normals{&normal};
    property.spTextures[1] = &normals;
    ShadowEffectData data{};
    property.spTexEffectData.m_pObject = &data;
    data.spTexture = &zOnly;
    NiTexture* source = &effect;
    std::memcpy(data.data + 8, &source, sizeof(source));
    const float colors[] = {1,2,3,4,5,6,7,8};
    const float params[] = {.25f, .75f, 3};
    const unsigned states[] = {D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA, D3DBLENDOP_SUBTRACT, D3DCMP_GREATER};
    std::memcpy(data.data + 0x0c, colors, sizeof(colors));
    std::memcpy(data.data + 0x4c, params, sizeof(params));
    std::memcpy(data.data + 0x5c, states, sizeof(states));
    SetupTextureEffect(shader, &geometry, &property, &key);
    assert(shader.finishes == 1 && property.clampReads == 2 && DAT_0126f74c == &pass);
    assert(stages[0].m_pkTexture == &normal && stages[1].m_pkTexture == &effect);
    for (unsigned i = 0; i < 2; ++i) {
        auto& sampler = groups[i].currentSamplers;
        assert(sampler.count == 2 && sampler.enabled[0] && sampler.enabled[1]);
        assert(sampler.values[0] == (i ? 1u : 3u) && sampler.values[1] == (i ? 3u : 1u));
        assert(stages[i].m_uiRefCount == i + 3);
    }
    const D3DRENDERSTATETYPE ids[] = {D3DRS_SRCBLEND, D3DRS_DESTBLEND, D3DRS_BLENDOP, D3DRS_ZFUNC};
    assert(device.count == 4);
    for (unsigned i = 0; i < 4; ++i)
        assert(device.calls[i].id == ids[i] && device.calls[i].value == states[i]);
    assert(!std::memcmp(&DAT_011fd8f4, colors, 16) && !std::memcmp(&DAT_011fd904, colors + 4, 16));
    assert(DAT_011fd85c == params[0] && DAT_011fd860 == params[1] && DAT_011fd914 == params[2]);
    const V4 fogColor{{.25f, .5f, .75f, 0}}, fogDepth{{14, 9, .125f, 0}}, zero{};
    assert(fogReads == 1 && !std::memcmp(&DAT_011fd924, &fogColor, 16));
    assert(!std::memcmp(&DAT_011fd934, &fogDepth, 16));

    shadowPasses[0x250] = nullptr;
    shadowPasses[0x251] = &pass;
    key.m_usShaderPassType = 0x251;
    normals.m_pObject = nullptr;
    source = nullptr;
    std::memcpy(data.data + 8, &source, sizeof(source));
    for (unsigned flag : {0u, 0x80u}) {
        DAT_0126f74c = &previous;
        property.ulFlags[0] = flag;
        SetupTextureEffect(shader, nullptr, &property, &key);
        assert(DAT_0126f74c == &pass && device.count == 4 && fogReads == 1);
        assert(stages[0].m_pkTexture == (flag ? &glossFallback : &normalFallback));
        assert(stages[1].m_pkTexture == &effectFallback);
        assert(!std::memcmp(&DAT_011fd924, &zero, 16) && !std::memcmp(&DAT_011fd934, &zero, 16));
    }
    assert(shader.finishes == 3 && property.clampReads == 6);
    shadowPasses[0x251] = nullptr;
    assert(!pass.refs);
    std::puts("Win32 shadow texture effect: loaders, presets, refcounts, pass selection, both stages, sampler states, blend/depth, fog and publication passed");
}
