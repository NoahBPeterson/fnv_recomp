// Test-only cache and recording endpoints. The descriptors live in a separate
// translation unit as they do in the game; comparison must be by identity.
#include "NiShaderRTTI.h"
#include <cassert>
#include <cstdio>
#include <cstring>

struct Descriptor
{
    const NiRTTI* record;
    const char* name;
    const NiRTTI* parent;
};

static const Descriptor expected[] = {
    { &NiShaderTypes::NiShader, "NiShader", nullptr },
    { &NiShaderTypes::NiD3DShaderInterface, "NiD3DShaderInterface", &NiShaderTypes::NiShader },
    { &NiShaderTypes::NiD3DShader, "NiD3DShader", &NiShaderTypes::NiD3DShaderInterface },
    { &NiShaderTypes::NiD3DDefaultShader, "NiD3DDefaultShader", &NiShaderTypes::NiD3DShader },
    { &NiShaderTypes::ShadowLightShader, "ShadowLightShader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::BSShaderBloodSplatter, "BSShaderBloodSplatter", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::WaterShader, "WaterShader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::SkyShader, "SkyShader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::ParticleShader, "ParticleShader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::TallGrassShader, "TallGrassShader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::PrecipitationShader, "PrecipitationShader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::SpeedTreeLeafShader, "SpeedTreeLeafShader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::BSDistantTreeShader, "BSDistantTreeShader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::Lighting30Shader, "Lighting30Shader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::BoltShader, "BoltShader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::BeamShader, "BeamShader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::VolumetricFogShader, "VolumetricFogShader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::BSShaderNoLighting, "BSShaderNoLighting", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::TileShader, "TileShader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::GeometryDecalShader, "GeometryDecalShader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::ParallaxShader, "ParallaxShader", &NiShaderTypes::ShadowLightShader },
    { &NiShaderTypes::SkinShader, "SkinShader", &NiShaderTypes::ShadowLightShader },
    { &NiShaderTypes::HairShader, "HairShader", &NiShaderTypes::ShadowLightShader },
    { &NiShaderTypes::SpeedTreeFrondShader, "SpeedTreeFrondShader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::SpeedTreeBranchShader, "SpeedTreeBranchShader", &NiShaderTypes::ShadowLightShader },
    { &NiShaderTypes::DistantLODShader, "DistantLODShader", &NiShaderTypes::NiD3DDefaultShader },
    { &NiShaderTypes::NiDX9FragmentShader, "NiDX9FragmentShader", &NiShaderTypes::NiD3DShader },
    { &NiShaderTypes::NiDX9ErrorShader, "NiDX9ErrorShader", &NiShaderTypes::NiD3DShader },
};
static_assert(sizeof(expected) / sizeof(expected[0]) == 28);
static_assert(sizeof(NiRTTI) == 8);

struct NiShader
{
    const NiRTTI* rtti = nullptr;
    const NiRTTI* GetRTTI() const { return rtti; }
    bool IsKindOfType(const NiRTTI*) const;
    NiShader* DynamicCast(const NiRTTI*);
};

static unsigned sequence;
struct BSShader : NiShader
{
    unsigned order = 0;
    void Reinitialize() { assert(!order); order = ++sequence; }
};
struct Slot { NiShader* m_pObject; };
static Slot s_shaderCache[35];
struct Recorder
{
    unsigned order = 0;
    void SetupShader() { assert(!order); order = ++sequence; }
};
static Recorder recorder;
static Recorder* DAT_011f91ac = &recorder;

#include "reload.inl"

int main()
{
    BSShader shaders[30];
    for (unsigned i = 0; i < 28; ++i)
    {
        const auto& entry = expected[i];
        assert(!std::strcmp(entry.record->m_pcName, entry.name));
        assert(entry.record->m_pkBaseRTTI == entry.parent);
        auto& shader = shaders[i];
        shader.rtti = entry.record;
        assert(shader.DynamicCast(entry.record) == &shader);
        assert(shader.DynamicCast(&NiShaderTypes::NiShader) == &shader);
        assert(!shader.DynamicCast(nullptr));
        s_shaderCache[i].m_pObject = &shader;
    }
    // One equal spelling in unrelated storage, another null descriptor.
    NiRTTI unrelated("NiD3DDefaultShader", &NiShaderTypes::NiD3DShader);
    shaders[28].rtti = &unrelated;
    s_shaderCache[28].m_pObject = &shaders[28];
    s_shaderCache[29].m_pObject = &shaders[29];
    s_shaderCache[34] = s_shaderCache[20]; // last slot, after a gap
    s_shaderCache[20] = {};
    BSShaderManager_ReloadShaders();
    unsigned order = 0;
    for (unsigned i = 0; i < 30; ++i)
    {
        if (i == 20)
            continue;
        assert(shaders[i].order == (i >= 3 && i <= 25 ? ++order : 0));
    }
    assert(shaders[20].order == 23 && sequence == 24 && recorder.order == 24);
    for (auto& slot : s_shaderCache)
        slot = {};
    recorder.order = sequence = 0;
    BSShaderManager_ReloadShaders();
    assert(sequence == 1 && recorder.order == 1);
    std::puts("PASS Win32: 28 shader descriptors, 23 ordered reloads, foreign and empty caches.");
}
