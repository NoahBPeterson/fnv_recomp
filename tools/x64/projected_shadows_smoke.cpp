// No device: supply a counted texture and the pass fields accessed by the real selectors.
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <cassert>
#include <cstdlib>
#include <cstdio>
#include "fnv_x64.h"
#include "NiPointer.h"
#include "BSProjectedShadows.h"
#include "bsnormalmap.h"

struct NiRefObject
{
    unsigned m_uiRefCount = 0, deletes = 0;
    void DeleteThis() { assert(!m_uiRefCount && !deletes); ++deletes; }
    void IncRefCount() { assert(!deletes); ++m_uiRefCount; }
    void DecRefCount() { assert(m_uiRefCount); if (!--m_uiRefCount) DeleteThis(); }
};
class NiTexture : public NiRefObject {};

struct BeamStage {
    void* m_pkTexture = nullptr;
    unsigned clamp = 0;
    void ApplyPairToState(unsigned mode) { clamp = mode; }
};
struct Slot { BeamStage* m_pObject; };
class NiD3DPass { public: struct { Slot m_pBase[16]; } m_kStages; };
static NiD3DPass* DAT_0126f74c;
struct S_00bcc590_Foo { void ParallaxShader_SetupStaticTextures(unsigned); };
struct ShaderPassSetup_bce800 { void SkinShader_SetupStaticTextures(unsigned); };

class NiRenderedTexture : public NiTexture {};
struct BSRenderedTexture : NiRefObject { NiPointer<NiRenderedTexture> spTexture[4]; };
struct ShadowSceneLight { NiPointer<BSRenderedTexture> spDynamicShadowMap; };
struct LightPass { ShadowSceneLight** m_ppShadowSceneLights; };
static LightPass* DAT_011f91e0;
static unsigned DAT_011f91e4;
namespace fnv_00bac950
{
struct Poly { NiTexture* base; NiTexture* s45() { return base; } };
struct Arg { Poly* p; };
struct Self {
    int s66() { return 66; }
    int TallGrassShader_SetupGeometryTextures(Arg*);
};
}
struct NiProperty { enum { SHADE = 3 }; };
struct NiPropertyState { NiProperty* m_aspProps[7]{}; };
struct BSShaderProperty { enum { TEXTYPE_DIFFUSE = 0, TEXTYPE_NORMAL = 1 }; };
class BSShaderPPLightingProperty : public NiProperty {
public:
    NiPointer<NiTexture>* spTextures[2]{};
    unsigned ulFlags[2]{};
    int GetClampNI() { return 3; }
};
class SpeedTreeBranchShader {
public:
    unsigned updates = 0;
    void ConfigureTextureStages() { ++updates; }
    void SetupTextures(NiPropertyState*);
};

#include "shadow_bodies.inl"
#include "bsprojectedshadows.inl"

static void checkBindings(NiTexture& shadow, NiTexture& mask)
{
    NiD3DPass pass{};
    BeamStage stages[16];
    NiTexture previous;
    for (unsigned i = 0; i < 16; ++i) {
        pass.m_kStages.m_pBase[i].m_pObject = &stages[i];
        stages[i].m_pkTexture = &previous;
    }
    DAT_0126f74c = &pass;
    auto expect = [&](unsigned first) {
        for (unsigned i = 0; i < 16; ++i) {
            assert(stages[i].m_pkTexture == (i == first ? &shadow : i == first + 1 ? &mask : &previous));
            stages[i].m_pkTexture = &previous;
        }
        assert(shadow.m_uiRefCount == 1 && mask.m_uiRefCount == 1);
    };
    S_00bcc590_Foo parallax;
    ShaderPassSetup_bce800 skin;
    parallax.ParallaxShader_SetupStaticTextures(0x162); expect(4);
    parallax.ParallaxShader_SetupStaticTextures(0xe2); expect(5);
    parallax.ParallaxShader_SetupStaticTextures(0xa4); expect(6);
    parallax.ParallaxShader_SetupStaticTextures(0x99); expect(16);
    parallax.ParallaxShader_SetupStaticTextures(0x94); expect(2);
    skin.SkinShader_SetupStaticTextures(0xe4); expect(5);
    skin.SkinShader_SetupStaticTextures(0x10d); expect(6);
    skin.SkinShader_SetupStaticTextures(0xc5); expect(16);
    skin.SkinShader_SetupStaticTextures(0x22c); expect(14);
    TallGrassShader_SetupPassTextures(0x1c); expect(1);
    TallGrassShader_SetupPassTextures(0x26b); expect(1);
    TallGrassShader_SetupPassTextures(0x26c); expect(16);
    TallGrassShader_SetupPassTextures(0x30); expect(2);
    TallGrassShader_SetupPassTextures(0x27f); expect(2);
    TallGrassShader_SetupPassTextures(0x280); expect(16);
    Lighting30::SetProjShadowMaps(&pass); expect(2);
    assert(!previous.deletes && !previous.m_uiRefCount);
    DAT_0126f74c = nullptr;
}

static void checkNormals(NiTexture& shadow, NiTexture& mask)
{
    NiD3DPass pass{};
    BeamStage stages[16];
    NiTexture previous, diffuse, normal, normal1, regular, alternate;
    NiPointer<NiTexture> base, layers[3];
    base = &diffuse;
    layers[0] = &normal;
    layers[1] = &normal1;
    BSShaderPPLightingProperty property;
    property.spTextures[0] = &base;
    property.spTextures[1] = layers;
    NiPropertyState state;
    state.m_aspProps[3] = &property;
    SpeedTreeBranchShader shader;
    for (unsigned i = 0; i < 16; ++i)
        pass.m_kStages.m_pBase[i].m_pObject = &stages[i];
    DAT_0126f74c = &pass;

    // FNV-1a on one byte per stage in ascending pass order: unchanged,
    // diffuse, normal, projected texture, projected mask. From PC selector
    // tables 00bd49b8 and 00bd4ac8. Dynamic 0x234 has its own check.
    unsigned long long hash = 0xcbf29ce484222325ull;
    for (unsigned id = 0; id <= 0x235; ++id)
    {
        if (id == 0x234) continue;
        DAT_011f91e4 = id;
        for (auto& stage : stages)
            stage.m_pkTexture = &previous;
        shader.SetupTextures(&state);
        for (auto& stage : stages)
        {
            auto* value = stage.m_pkTexture;
            const unsigned tag = value == &previous ? 0 : value == &diffuse ? 1 :
                value == &normal ? 2 : value == &shadow ? 3 : value == &mask ? 4 : 5;
            assert(tag < 5 && stage.clamp == 0);
            hash = (hash ^ tag) * 0x100000001b3ull;
        }
    }
    assert(hash == 0xf307ffcae5fde711ull && shader.updates == 0x235);

    // Stage 6 must receive the selected layer, not the texture at index 6.
    BSShaderTextures::SetNormalMap(&property, 6, 1);
    assert(stages[6].m_pkTexture == &normal1 && stages[6].clamp == 3);
    DAT_011f9510 = &regular;
    DAT_011f9518 = &alternate;
    property.ulFlags[0] = 0x40;
    BSShaderTextures::SetNormalMap(&property, 1, 2);
    assert(stages[1].m_pkTexture == &regular);
    property.ulFlags[0] = 0xc0;
    BSShaderTextures::SetNormalMap(&property, 1, 2);
    assert(stages[1].m_pkTexture == &alternate && stages[1].clamp == 3);
    DAT_011f91e4 = 0x7e;
    shader.SetupTextures(&state);
    assert(stages[0].m_pkTexture == &normal);
    layers[0] = static_cast<NiTexture*>(nullptr);
    shader.SetupTextures(&state);
    assert(stages[0].m_pkTexture == &alternate);
    assert(diffuse.m_uiRefCount == 1 && normal1.m_uiRefCount == 1 && normal.deletes == 1);
    assert(regular.m_uiRefCount == 1 && alternate.m_uiRefCount == 1);
    ReleaseShaderTextures();
    assert(regular.deletes == 1 && alternate.deletes == 1);
    shader.SetupTextures(&state);
    assert(!stages[0].m_pkTexture);
    DAT_0126f74c = nullptr;
}

static void checkDynamicBindings()
{
    NiD3DPass pass{};
    BeamStage stages[16];
    NiTexture previous, base;
    for (unsigned i = 0; i < 16; ++i) {
        pass.m_kStages.m_pBase[i].m_pObject = &stages[i];
        stages[i].m_pkTexture = &previous;
    }
    DAT_0126f74c = &pass;
    auto expect = [&](unsigned slot, NiTexture* texture) {
        assert(stages[0].m_pkTexture == &base);
        for (unsigned i = 1; i < 16; ++i) {
            assert(stages[i].m_pkTexture == (i == slot ? texture : &previous));
            stages[i].m_pkTexture = &previous;
        }
        stages[0].m_pkTexture = &previous;
    };
    NiRenderedTexture shadow, other;
    BSRenderedTexture target;
    target.spTexture[0] = &shadow;
    target.spTexture[1] = &other;
    ShadowSceneLight light;
    light.spDynamicShadowMap = &target;
    ShadowSceneLight* lights[] = { &light, nullptr };
    LightPass entry{lights};

    fnv_00bac950::Poly property{&base};
    fnv_00bac950::Arg state{&property};
    fnv_00bac950::Self grass;
    for (unsigned id = 0x283; id <= 0x288; ++id) {
        const bool active = id >= 0x284 && id <= 0x287;
        DAT_011f91e0 = active ? &entry : nullptr;
        DAT_011f91e4 = id;
        assert(grass.TallGrassShader_SetupGeometryTextures(&state) == 66);
        expect(active ? 1 : 16, &shadow);
    }
    NiPointer<NiTexture> diffuse;
    diffuse = &base;
    BSShaderPPLightingProperty prop;
    prop.spTextures[0] = &diffuse;
    NiPropertyState geom;
    geom.m_aspProps[3] = &prop;
    SpeedTreeBranchShader shader;
    DAT_011f91e4 = 0x151;
    shader.SetupTextures(&geom);
    expect(16, nullptr);
    DAT_011f91e0 = &entry;
    DAT_011f91e4 = 0x234;
    shader.SetupTextures(&geom);
    expect(6, &shadow);
    assert(shadow.m_uiRefCount == 1 && other.m_uiRefCount == 1 && target.m_uiRefCount == 1);

    light.spDynamicShadowMap = static_cast<BSRenderedTexture*>(nullptr);
    shader.SetupTextures(&geom);
    expect(6, nullptr);
    assert(shader.updates == 3);
    DAT_011f91e4 = 0x287;
    assert(grass.TallGrassShader_SetupGeometryTextures(&state) == 66);
    expect(1, nullptr);
    DAT_011f91e0 = nullptr;
    DAT_0126f74c = nullptr;
}

int main()
{
    checkDynamicBindings();
    for (unsigned pass = 0; pass < 2; ++pass) {
        NiTexture a, b;
        assert(!BSShaderManager_GetProjectedShadowTexture() && !BSShaderManager_GetProjectedShadowMaskTexture());
        BSShaderManager_SetProjectedShadowTexture(&a);
        BSShaderManager_SetProjectedShadowTexture(&a);
        assert(!a.deletes && a.m_uiRefCount == 1);
        BSShaderManager_SetProjectedShadowMaskTexture(&a);
        BSShaderManager_SetProjectedShadowMaskTexture(&a);
        assert(!a.deletes && a.m_uiRefCount == 2);
        BSShaderManager_SetProjectedShadowTexture(&b);
        assert(!a.deletes && !b.deletes && a.m_uiRefCount == 1 && b.m_uiRefCount == 1);
        DAT_011f9510 = &a;
        DAT_011f95d4 = &b;
        assert(a.m_uiRefCount == 2 && b.m_uiRefCount == 2);
        ReleaseShaderTextures();
        assert(!a.deletes && !b.deletes && a.m_uiRefCount == 1 && b.m_uiRefCount == 1);
        checkBindings(b, a);
        checkNormals(b, a);
        if (pass) {
            BSShaderManager_SetProjectedShadowMaskTexture(nullptr);
            assert(a.deletes == 1 && !b.deletes && BSShaderManager_GetProjectedShadowTexture() == &b);
        } else {
            BSShaderManager_SetProjectedShadowTexture(nullptr);
            assert(b.deletes == 1 && !a.deletes && BSShaderManager_GetProjectedShadowMaskTexture() == &a);
        }
        BSShaderManager_SetProjectedShadowTexture(nullptr);
        BSShaderManager_SetProjectedShadowMaskTexture(nullptr);
        assert(a.deletes == 1 && b.deletes == 1 && !a.m_uiRefCount && !b.m_uiRefCount);
    }
    std::puts("Projected shadows: independent cleanup, SpeedTree selectors, normal layers and defaults, Lighting30 and dynamic lights passed");
}
