// The device is the pass-pool fixture's recording device. Program handles below
// are reference-counted tokens; no shader bytecode, rendering or I/O is needed.
#include "NiTexture.h"
#include "skin_passes.inl"

using fnv_00c124c0::ShaderInitialization;
using SkinShaderPasses::passes;
static unsigned visits;

static void __fastcall Preset(int* self)
{
    for (const auto& p : passes)
        assert(p.m_pObject && p.m_pObject->m_uiRefCount == 1);
    ++visits;
    reinterpret_cast<ShaderInitialization*>(self)->SkinShader_PresetPasses();
}

static void Verify(const ShaderInitialization& shader)
{
    unsigned total = 0;
    for (unsigned i = 0; i < 26; ++i)
    {
        NiD3DPass& p = *passes[i].m_pObject;
        for (unsigned other = 0; other < i; ++other)
            assert(&p != passes[other].m_pObject);
        assert(p.m_uiRefCount == 1 && p.m_bRendererOwned);
        const unsigned vertex = i < 16 ? (i ^ 8) : i;
        assert(p.m_spVertexShader.m_pObject == shader.vertexShaders[vertex]);
        assert(p.m_spPixelShader.m_pObject == shader.pixelShaders[vertex / 2]);
        const bool blend = i >= 16 && i < 20;
        const unsigned count = i < 8 ? 7 : blend ? 5 : 8;
        assert(p.m_uiStageCount == count && p.m_uiCurrentStage == count);
        assert(p.m_kStages.m_usSize == count && p.m_kStages.m_usESize == count);
        assert(p.m_uiTexturesPerPass == unsigned(i < 20 && DAT_011f9534.m_pObject));
        total += count;
        for (unsigned j = 0; j < count; ++j)
        {
            const auto& s = *p.m_kStages.m_pBase[j].m_pObject;
            assert(s.m_uiStage == j && s.m_uiRefCount == 1 && s.m_bPooled);
            const bool texture = i < 20 && j == (blend ? 3 : count - 3);
            assert(s.m_pkTexture == (texture ? DAT_011f9534.m_pObject : nullptr));
            if (texture)
                assert(s.m_uiTextureFormat == 1);
            const bool clamp = texture || (!blend && j == count - 1);
            const auto& sampler = s.m_pTextureState->currentSamplers;
            assert(sampler.count == 5 && s.unk00 == 6);
            assert(sampler.values[0] == (clamp ? 3u : 1u) && sampler.values[1] == sampler.values[0]);
            assert(sampler.values[2] == 3 && sampler.values[3] == 3 && sampler.values[4] == 2);
        }
        auto& group = *p.m_pkRenderStateGroup;
        assert(group.savedCount == (blend ? 3u : 6u) && !group.ordinaryCount);
        auto check = [&](unsigned id, unsigned value) {
            bool saved = false;
            auto* entry = group.FindRenderStateEntry(id, saved);
            assert(saved && entry && entry->value == value);
        };
        check(168, 15);
        if (blend)
        {
            check(19, 2); check(20, 2);
        }
        else
        {
            check(27, 0); check(15, 0); check(7, 1); check(23, 4); check(14, 1);
        }
    }
    assert(total == 188);
    // FNV-1a over the 58 little-endian dwords written at PC 00c124c0,
    // ordered by destination address (not the order in the source table).
    unsigned long long hash = 0xcbf29ce484222325ull;
    for (int* value : fnv_00c124c0::masks)
        for (unsigned shift = 0; shift < 32; shift += 8)
            hash = (hash ^ ((*value >> shift) & 255u)) * 0x100000001b3ull;
    assert(hash == 0xe89de5052798cad5ull);
}

int main()
{
    assert(FnvMemory::Initialize());
    BSStageState::InitializeTables();
    BSStageState::InitializeSamplers(0x4000400, 0);
    NiD3DRenderStateGroup_InitializePools();
    NiD3DTextureStageGroup_InitializePools();
    CreateStagePool();
    fnv_00e80150::NiD3DPass_InitializePools();
    NiD3DPass_SetMaxTextureBlendStages(4);
    NiD3DPass_SetMaxSamplers(8);

    ShaderInitialization shader{};
    void* methods[87]{};
    methods[86] = reinterpret_cast<void*>(&Preset);
    shader.prefix[0] = methods;
    NiRefObject vertex[26], pixel[13], texture;
    for (unsigned i = 0; i < 26; ++i)
    {
        vertex[i].IncRefCount();
        shader.vertexShaders[i] = reinterpret_cast<NiD3DVertexShader*>(&vertex[i]);
    }
    for (unsigned i = 0; i < 13; ++i)
    {
        pixel[i].IncRefCount();
        shader.pixelShaders[i] = reinterpret_cast<NiD3DPixelShader*>(&pixel[i]);
    }

    for (unsigned cycle = 0; cycle < 3; ++cycle)
    {
        DAT_011f9534.m_pObject = cycle == 1 ? nullptr : reinterpret_cast<NiTexture*>(&texture);
        assert(fnv_00c12480::SkinShader_LoadStagesAndPasses(reinterpret_cast<int*>(&shader)));
        assert(visits == cycle + 1);
        Verify(shader);
        auto* keep = passes[16]->m_kStages.m_pBase[4].m_pObject;
        passes[16]->m_uiStageCount = 4;
        shader.SkinShader_PresetPasses();
        assert(passes[16]->m_uiStageCount == 4 && passes[16]->m_kStages.m_pBase[4].m_pObject == keep);
        passes[16]->m_uiStageCount = 5;
        Verify(shader);
        for (const auto& v : vertex) assert(v.m_uiRefCount == 2);
        for (const auto& p : pixel) assert(p.m_uiRefCount == 3);
        assert(!texture.m_uiRefCount);
    }
    DAT_011f9534.m_pObject = nullptr;
    {
        // Keep the final slot alive. Cleanup relinquishes ownership, not the
        // resources still used by a retained pass, and is safe to repeat.
        NiPointer<NiD3DPass> retained;
        retained = passes[25];
        assert(retained->m_uiRefCount == 2);
        for (unsigned call = 0; call < 2; ++call)
        {
            ReleaseSkinShaderPasses();
            for (const auto& slot : passes) assert(!slot.m_pObject);
            assert(DAT_0126f72c->available == 55 && retained->m_uiRefCount == 1);
            assert(retained->m_pkRenderStateGroup && retained->m_uiStageCount == 8);
            assert(retained->m_kStages.m_pBase[7].m_pObject->m_uiRefCount == 1);
            assert(vertex[25].m_uiRefCount == 2 && pixel[12].m_uiRefCount == 2);
            assert(vertex[24].m_uiRefCount == 1);
        }
    }
    ReleaseSkinShaderPasses();
    for (const auto& v : vertex) assert(v.m_uiRefCount == 1);
    for (const auto& p : pixel) assert(p.m_uiRefCount == 1);
    assert(DAT_0126f72c->available == 56);
    unsigned total = 0;
    for (auto* block = DAT_0126f6cc->blocks; block; block = block->next)
        total += block->count;
    assert(total == DAT_0126f6cc->available);
    ClearSpawnedObject();
    DestroyStagePool();
    assert(!DAT_0126f6cc && DAT_0126f9a0->available == total);
    NiD3DTextureStageGroup_ShutdownPools();
    NiD3DRenderStateGroup_ShutdownPools();
    std::puts("PASS Win32 skin: 26 passes, 188 stage assignments, 58 masks, replacement and release.");
}
