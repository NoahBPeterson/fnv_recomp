#include "BSShaderLevels.inl"
// Compile the production presets, their pass helpers, and first-light branch.
// The sink records outgoing operations without a renderer or installed game.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Win32 with active checks required
#endif
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiPointer.h"
#include "BSShaderStage.h"

static unsigned trace, acquired, released, states, masks;
static void Record(std::initializer_list<unsigned> words)
{
    for (unsigned value : words)
        trace = (trace ^ value) * 16777619u;
}

struct Referenced
{
    unsigned id = 0, refs = 0;
    void IncRefCount() { ++refs; }
    void DecRefCount() { assert(refs); --refs; }
};
struct NiD3DVertexShader : Referenced {};
struct NiD3DPixelShader : Referenced {};
class NiTexture {};
static NiTexture texture;
static struct { NiTexture* m_pObject; } DAT_011f9534{&texture};
static NiTexture firstTexture, secondTexture;
static struct { NiTexture* m_pObject; } DAT_011f953c{&firstTexture}, DAT_011f9540{&secondTexture};
static float DAT_01200458 = -0.015625f;

BeamStage::~BeamStage() = default;
StageReturn::StageReturn() : BeamStage{} {}
static StageReturn pool[853];
void StageReturn::ReturnToPool() { ++released; }
void AssignStageFromPool(StageReturn*& stage)
{
    assert(acquired < sizeof(pool) / sizeof(*pool));
    if (stage)
        stage->DecRefCount();
    stage = &pool[acquired++];
    assert(!stage->m_uiRefCount);
    stage->m_pkTexture = nullptr;
    stage->m_uiTextureFormat = 0;
    stage->IncRefCount();
}

static unsigned TextureId(const BeamStage& stage)
{
    if (stage.m_pkTexture == &firstTexture)
        return 2;
    if (stage.m_pkTexture == &secondTexture)
        return 3;
    assert(!stage.m_pkTexture || stage.m_pkTexture == &texture);
    return stage.m_pkTexture != nullptr;
}

void ConfigureBeamStage(BeamStage* stage, unsigned index, unsigned address, unsigned mip, bool aniso)
{
    assert(stage == &pool[acquired - 1]);
    Record({1, index, address, mip, unsigned(aniso), TextureId(*stage), stage->m_uiTextureFormat});
    stage->m_uiStage = index;
}

void BeamStage::ApplyPairToState(unsigned mode)
{
    Record({2, m_uiStage, mode});
}

template<class T, unsigned kind>
struct ProgramSlot
{
    NiPointer<T> shader;
    unsigned owner = 0;
    void operator=(T* program)
    {
        Record({kind, owner, program->id});
        shader = program;
    }
};

struct NiD3DPass : Referenced
{
    void DecRefCount()
    {
        Referenced::DecRefCount();
        if (refs == 0)
            Record({8, id});
    }

    unsigned m_uiCurrentStage = 0, m_uiStageCount = 0;
    ProgramSlot<NiD3DVertexShader, 4> m_spVertexShader;
    ProgramSlot<NiD3DPixelShader, 5> m_spPixelShader;
    NiPointer<StageReturn> stages[18]; // up to 16 appended from an initial cursor of 2
    struct { NiPointer<StageReturn>* m_pBase; } m_kStages{stages};
    unsigned GetStageCount() const;
    void AppendStage(BeamStage*);
    void SetVertexShader(NiD3DVertexShader*);
    void SetPixelShader(NiD3DPixelShader*);

    void NiD3DPass_SetStage(unsigned index, BeamStage* stage)
    {
        assert(index < 18 && stage == &pool[acquired - 1] && refs == 2);
        Record({3, id, index, stage->m_uiStage, TextureId(*stage), stage->m_uiTextureFormat});
        stages[index] = &pool[acquired - 1];
        if (index == m_uiCurrentStage)
            ++m_uiCurrentStage;
        ++m_uiStageCount;
    }

    void SetRenderState(unsigned key, unsigned value, bool save)
    {
        assert(refs == 2);
        Record({6, id, key, value, unsigned(save)});
        ++states;
    }
};

struct MaskTable
{
    unsigned kind;
    struct Slot
    {
        unsigned kind, index;
        void operator=(unsigned value)
        {
            Record({7, kind, index, value});
            ++masks;
        }
    };
    Slot operator[](unsigned index) { return {kind, index}; }
};

namespace BSBatchPass
{
    NiPointer<NiD3DPass> shadowPasses[759];
    MaskTable vertexEnable{0}, pixelEnable{1}, vertexDisable{2}, pixelDisable{3};
}

void BeamStage::NiD3DTextureStage_SetFilterMode(unsigned mode)
{
    for (unsigned slot : {561u, 562u, 563u})
        if (BSBatchPass::shadowPasses[slot]->stages[6].m_pObject == this)
        {
            Record({9, slot, mode});
            return;
        }
    assert(false);
}

// Intercept only the lookup to observe the cursor, return kind and call count.
static unsigned DAT_011f91b8;
static const float DAT_011FA0C0[4] = {1.0f, 2.0f, 3.0f, 4.0f};
struct ShadowSceneLight { bool bPointLight; };
struct BSShaderLightingProperty
{
    ShadowSceneLight* first;
    unsigned calls = 0;
    ShadowSceneLight* GetFirstActiveLight(void*& cursor)
    {
        assert(!cursor);
        ++calls;
        cursor = this;
        DAT_011f91b8 = DAT_011f91b8 == 10 ? 0 : 10; // The mode is sampled before lookup.
        return first;
    }
};

#include "shadow_presets.inl"

static void CheckLightBranch()
{
    ShadowSceneLight directional{false}, point{true};
    ShadowSceneLight* variants[] = {nullptr, &directional, &point};
    for (unsigned mode : {0u, 10u})
        for (auto* first : variants)
        {
            BSShaderLightingProperty property{first};
            DAT_011f91b8 = mode;
            const Quad119 original = {5, 6, 7, 8};
            Quad119 color = original;
            LightBranch(&property, 0x24a, color);
            assert(!property.calls && !std::memcmp(&color, &original, sizeof(color)));
            LightBranch(&property, 0x24b, color);
            assert(property.calls == 1);
            const Quad119 gray = {0.5f, 0.5f, 0.5f, 1};
            if (first == &point)
                assert(!std::memcmp(&color, &original, sizeof(color)));
            else if (mode == 10)
                assert(!std::memcmp(&color, &gray, sizeof(color)));
            else
                assert(!std::memcmp(&color, DAT_011FA0C0, sizeof(color)));
        }
}

static void Check(void (*preset)(), unsigned count, unsigned current,
                  unsigned stageCount, unsigned stateCount, unsigned maskCount, unsigned expected)
{
    using namespace BSBatchPass;
    static NiD3DPass passes[759];
    static NiD3DVertexShader vs[156];
    static NiD3DPixelShader ps[208];
    static StageReturn existing[3];
    for (unsigned i = 0; i < 759; ++i)
    {
        auto& pass = passes[i];
        pass.id = pass.m_spVertexShader.owner = pass.m_spPixelShader.owner = i;
        pass.m_uiStageCount = count;
        pass.m_uiCurrentStage = current;
        if (preset == ShadowLightShader_PresetADTSPasses_2x && count >= 8 && i >= 561 && i <= 563)
            pass.stages[6] = &existing[i - 561];
        shadowPasses[i] = &pass;
    }
    for (unsigned i = 0; i < 156; ++i)
    {
        vs[i].id = i;
        shadowVertexShaders[i] = &vs[i];
    }
    for (unsigned i = 0; i < 208; ++i)
    {
        ps[i].id = i;
        shadowPixelShaders[i] = &ps[i];
    }

    trace = 2166136261u;
    acquired = released = states = masks = 0;
    preset();
    assert(acquired == stageCount && states == stateCount && masks == maskCount);
    if (trace != expected)
        std::fprintf(stderr, "count %u cursor %u: trace %08x expected %08x\n", count, current, trace, expected);
    assert(trace == expected);

    for (auto& pass : passes)
    {
        const bool cleared = preset == ShadowLightShader_PresetAmbDiffTexPasses_1x &&
            (pass.id == 110 || pass.id == 136 || pass.id == 121 || pass.id == 146);
        assert(pass.refs == (cleared ? 0u : 1u));
        assert(shadowPasses[pass.id].m_pObject == (cleared ? nullptr : &pass));
        pass.m_spVertexShader.shader = nullptr;
        pass.m_spPixelShader.shader = nullptr;
        for (auto& stage : pass.stages)
            stage = nullptr;
        shadowPasses[pass.id] = nullptr;
    }
    const unsigned prior = preset == ShadowLightShader_PresetADTSPasses_2x && count >= 8 ? 3 : 0;
    assert(released == acquired + prior);
    for (auto& program : vs)
    {
        shadowVertexShaders[program.id] = nullptr;
        assert(!program.refs);
    }
    for (auto& program : ps)
    {
        shadowPixelShaders[program.id] = nullptr;
        assert(!program.refs);
    }
}

int main()
{
    // Expected word hashes from the PC traces at 0x00be39e0, 0x00bf66c0,
    // 0x00bebd20 and 0x00bf96b0. Tags 1..8 cover setup, clamp, install,
    // VS, PS, state, masks and pass releases in their original order.
    CheckLightBranch();
    // Slot 120 installs four stages below three, not below four.
    Check(ShadowLightShader_PresetAmbDiffTexPasses_1x, 0, 0, 95, 207, 98, 0x48268e7eu);
    Check(ShadowLightShader_PresetAmbDiffTexPasses_1x, 0, 2, 95, 207, 98, 0x06edc038u);
    Check(ShadowLightShader_PresetAmbDiffTexPasses_1x, 2, 2, 63, 207, 98, 0x8eb0a2d0u);
    Check(ShadowLightShader_PresetAmbDiffTexPasses_1x, 3, 2, 20, 207, 98, 0xef0b1096u);
    Check(ShadowLightShader_PresetAmbDiffTexPasses_1x, 4, 2, 0, 207, 98, 0x4c0bdb9au);
    Check(ShadowLightShader_PresetADPasses_2x, 0, 0, 112, 80, 56, 0xbfdf11e1u);
    Check(ShadowLightShader_PresetADPasses_2x, 6, 2, 112, 80, 56, 0xbfdf11e1u);
    Check(ShadowLightShader_PresetADPasses_2x, 7, 2, 0, 80, 56, 0xda97ff29u);
    // Revisit 296 with its updated count; offset the cursor to catch a
    // fixed stage zero where the game appends to the current stage.
    Check(ShadowLightShader_PresetADTPasses_2x, 0, 0, 228, 154, 123, 0x9788e8b5u);
    Check(ShadowLightShader_PresetADTPasses_2x, 0, 2, 228, 154, 123, 0x812f65bdu);
    Check(ShadowLightShader_PresetADTPasses_2x, 1, 2, 224, 154, 123, 0xa21e9579u);
    Check(ShadowLightShader_PresetADTPasses_2x, 7, 2, 224, 154, 123, 0xa21e9579u);
    Check(ShadowLightShader_PresetADTPasses_2x, 8, 2, 0, 154, 123, 0x3297c3f6u);
    Check(ShadowLightShader_PresetSpecularPasses_2x, 0, 0, 120, 40, 44, 0x1b8ba4f5u);
    Check(ShadowLightShader_PresetSpecularPasses_2x, 0, 2, 120, 40, 44, 0x7d29b4c1u);
    Check(ShadowLightShader_PresetSpecularPasses_2x, 5, 2, 120, 40, 44, 0x7d29b4c1u);
    Check(ShadowLightShader_PresetSpecularPasses_2x, 6, 2, 0, 40, 44, 0x4eec0e3du);
    // PC BF0720, including tag 9 (stage-six filter), the quality stride,
    // the 561 state-write order and the pre-populated pass path.
    auto adts = [](unsigned count, unsigned mode, unsigned quality, unsigned hash) {
        BSShaderLevels::shadowMode = mode;
        BSShaderLevels::shadowFilter = quality;
        Check(ShadowLightShader_PresetADTSPasses_2x, count, 0, count < 8 ? 328 : 0, 198, 161, hash);
    };
    adts(0, 0, 0, 0x8a9ef6ec);
    adts(7, 1, 0, 0x0144d7cd);
    adts(8, 2, 1, 0x91d30187);
    adts(8, 3, 0, 0xc208fb1e);
    adts(0, 3, 1, 0x1aed8cca);
    adts(0, 3, 2, 0x63aaca70);
    // PC BFC860, including both texture choices for 560 and repeated 548.
    auto landscape = [](unsigned count, unsigned cursor, bool textureFlag, unsigned countNew, unsigned hash) {
        BSShaderLevels::useNoiseMap = textureFlag;
        Check(ShadowLightShader_PresetLandscape_2x, count, cursor, countNew, 91, 264, hash);
    };
    landscape(0, 0, false, 853, 0xdf48de4c);
    landscape(0, 2, true,  853, 0x836d8285);
    landscape(1, 1, false, 853, 0x8c180e0b);
    landscape(2, 2, true,  838, 0x00b62b1b);
    landscape(3, 2, false, 832, 0xfba1fe8b);
    landscape(4, 2, false, 824, 0xb4eabcf7);
    landscape(14, 0, false, 432, 0x4383124f);
    landscape(16, 0, false,   0, 0x75690d0f);
    std::puts("Win32 SLS1 + SLS2: 213 preset rows, stage gates, bindings, masks, states, releases and first-light cursor passed");
}
