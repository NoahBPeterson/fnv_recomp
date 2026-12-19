// CPU-only fixtures for the generated Win32 shader bodies. The renderer
// boundary records requests, but never creates a device or draws a frame.
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "fnv_x64.h"
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiPointer.h"
#include "bsrandom.h"
#include "fnv_native_allocator.h"
#include "AutoMemContext.h"
#include "BSShaderFactories.h"

struct NiRefObject {
    unsigned m_uiRefCount = 0;
    void IncRefCount() { ++m_uiRefCount; }
    void DecRefCount() { assert(m_uiRefCount); --m_uiRefCount; }
};
class NiTexture : public NiRefObject {};
class NiShader : public NiRefObject {};
struct BSShaderManager { static NiShader* GetShader(unsigned); };
static bool DAT_011f9508, DAT_011f94a6;
static NiShader shaders[35];
static unsigned creations[35], draws;
static bool failCreation;

static NiShader* create(unsigned index)
{
    assert(FnvMemory::Context() == 5);
    if (index == 4)
        assert(shaders[1].m_uiRefCount == 1);
    ++creations[index];
    return failCreation ? nullptr : &shaders[index];
}

void BSShaderFactories::DrawDebugSlots(NiShader* shader, void* destination)
{
    assert(shader == &shaders[9] && shader->m_uiRefCount == 1 && !destination);
    assert(FnvMemory::Context() == 2);
    ++draws;
}

struct ParticleInitializer {
    void* pParticles;
    unsigned count;
    unsigned FUN_00ba52d0() const { return count; }
    float m_fParticleParameter5 = 4, m_fParticleParameter6 = 1;
    float m_fParticleParameter7 = 8, m_fParticleParameter8 = 4;
    float m_fRotation = 35, m_fParticleParameter9 = 10;
    float m_fParticleParameter10 = 45, m_fParticleParameter11 = 20;
    float m_fParticleParameter12 = 4, m_fParticleParameter13 = 8;
    float fScaleTime = 0;
    int iParticleCount = 12;
    void InitParticles(float);
};
#include "shader_bodies.inl"

static void checkCache()
{
    static_assert(sizeof(s_shaderCache) == 0x8c);
    AutoMemContext outer(2);
    bool active[35]{};
    for (auto i : occupied)
        active[i] = true;
    for (auto& count : creations)
        count = 0;
    draws = 0;
    DAT_011f9508 = false;
    assert(!BSShaderManager::GetShader(32));
    BSShaderManager_RenderDebugTexture();
    assert(!draws && !creations[9]);
    DAT_011f9508 = true;
    DAT_011f94a6 = false;
    assert(!BSShaderManager::GetShader(0) && !BSShaderManager::GetShader(29));
    assert(!BSShaderManager::GetShader(35) && !BSShaderManager::GetShader(~0u));
    assert(!creations[29]);
    DAT_011f94a6 = true;
    failCreation = true;
    BSShaderManager_RenderDebugTexture();
    assert(!draws && creations[9] == 1 && !shaders[9].m_uiRefCount);
    failCreation = false;
    creations[9] = 0;
    BSShaderManager_RenderDebugTexture();
    BSShaderManager_RenderDebugTexture();
    assert(draws == 2 && creations[9] == 1);
    assert(BSShaderManager::GetShader(4) == &shaders[4] && creations[1] == 1);
    for (unsigned i = 0; i < 35; ++i) {
        NiShader* expected = active[i] ? &shaders[i] : nullptr;
        assert(BSShaderManager::GetShader(i) == expected);
        assert(BSShaderManager::GetShader(i) == expected);
        const unsigned expectedCount = active[i] ? 1u : 0u;
        assert(creations[i] == expectedCount && shaders[i].m_uiRefCount == expectedCount);
        assert(FnvMemory::Context() == 2);
    }
    s_shaderCache[32] = &shaders[32];
    assert(shaders[32].m_uiRefCount == 1);
    NiShader replacement;
    s_shaderCache[32] = &replacement;
    assert(!shaders[32].m_uiRefCount && replacement.m_uiRefCount == 1);
    for (auto& slot : s_shaderCache)
        slot = static_cast<NiShader*>(nullptr);
    for (auto& shader : shaders)
        assert(!shader.m_uiRefCount);
    assert(!replacement.m_uiRefCount);

    NiTexture shared, last;
    DAT_011f9510 = &shared;
    DAT_011f9514 = &shared;
    DAT_011f95d4 = &last;
    assert(shared.m_uiRefCount == 2 && last.m_uiRefCount == 1);
    ReleaseShaderTextures();
    ReleaseShaderTextures();
    assert(!shared.m_uiRefCount && !last.m_uiRefCount);
}

static void checkParticles(unsigned seed)
{
    MersenneTwister reference;
    reference.BSRandom_Seed(seed);
    auto* random = MersenneTwister::GetRandomGenerator();
    random->BSRandom_Seed(seed);
    Particle values[4]{};
    ParticleInitializer emitter{values, 3};
    emitter.InitParticles(7.5f);
    assert(emitter.fScaleTime == 7.5f && !emitter.iParticleCount && !values[3].fTime);
    auto draw = [&] { return reference.GetRandomUInt(~0u) / 4294967296.0; };
    for (unsigned i = 0; i < 3; ++i) {
        const auto& p = values[i];
        assert(p.fTime == -10000 && std::abs(p.unk1C - (0.75 + draw() * 0.5)) < 1e-6);
        assert(std::abs(p.unk20 - (25 + draw() * 20) * 0.0174532924) < 1e-6);
        assert(std::abs(p.unk24 - (25 + draw() * 40) * 0.0174532924) < 1e-6);
        assert(std::abs(p.unk28 - (0.5 + draw())) < 1e-6);
        unsigned x = reference.GetRandomUInt(4);
        unsigned y = reference.GetRandomUInt(8);
        assert(p.unk2C == x / 4.0f + 100 * (y / 8.0f));
    }
    assert(random->GetRandomUInt(~0u) == reference.GetRandomUInt(~0u));
}

int main()
{
    for (unsigned i = 1; i <= 3; ++i) {
        AutoMemContext caller(16);
        checkCache();
        assert(FnvMemory::Context() == 16);
        checkParticles(71 * i);
    }
    std::puts("Win32 Shader: 23 factory slots, debug reuse, cache ownership, textures and particle draws passed");
}
