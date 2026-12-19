// No device: supply a counted texture and the pass fields accessed by the real selectors.
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <cassert>
#include <cstdio>
#include "fnv_x64.h"
#include "NiPointer.h"
#include "BSProjectedShadows.h"

struct NiRefObject
{
    unsigned m_uiRefCount = 0, deletes = 0;
    void DeleteThis() { assert(!m_uiRefCount && !deletes); ++deletes; }
    void IncRefCount() { assert(!deletes); ++m_uiRefCount; }
    void DecRefCount() { assert(m_uiRefCount); if (!--m_uiRefCount) DeleteThis(); }
};
class NiTexture : public NiRefObject {};

struct Stage { NiTexture* m_pkTexture = nullptr; };
struct Slot { Stage* m_pObject; };
struct Pass { struct { Slot m_pBase[16]; } m_kStages; };
static Pass* DAT_0126f74c;
struct S_00bcc590_Foo { void ParallaxShader_SetupStaticTextures(unsigned); };
struct ShaderPassSetup_bce800 { void SkinShader_SetupStaticTextures(unsigned); };

#include "shadow_bodies.inl"
#include "bsprojectedshadows.inl"

static void checkBindings(NiTexture& shadow, NiTexture& mask)
{
    Pass pass{};
    Stage stages[16];
    for (unsigned i = 0; i < 16; ++i)
        pass.m_kStages.m_pBase[i].m_pObject = &stages[i];
    DAT_0126f74c = &pass;
    auto expect = [&](unsigned first) {
        for (unsigned i = 0; i < 16; ++i) {
            assert(stages[i].m_pkTexture == (i == first ? &shadow : i == first + 1 ? &mask : nullptr));
            stages[i].m_pkTexture = nullptr;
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
    DAT_0126f74c = nullptr;
}

int main()
{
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
        checkBindings(b, a);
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
    std::puts("Projected shadows: shared owner, replacement, independent cleanup and 15 pass selectors passed");
}
