// Program tokens exercise the real NiRefObject and NiPointer lifetimes.
// Rendering or fetching a GPU handle would be outside this test.
class NiD3DShaderProgram : public NiRefObject {};
class NiD3DVertexShader : public NiD3DShaderProgram
{
public:
    bool UsesSoftwareVP() const { std::abort(); }
    IDirect3DVertexShader9* GetVertexShaderHandle() const { std::abort(); }
};
class NiD3DPixelShader : public NiD3DShaderProgram
{
public:
    IDirect3DPixelShader9* GetD3DPixelShader() { std::abort(); }
};

#include "pass_pool.inl"
#undef IDirect3DDevice9

// Only the arrays accessed by the extracted production method.
class BSShaderNoLighting
{
public:
    NiPointer<NiD3DPass> spRenderPass[30];
    NiPointer<NiD3DVertexShader> m_spTreeVertexShader[28];
    NiPointer<NiD3DPixelShader> m_spPixelShaderVariants[7];
    bool LoadStagesAndPasses();
};

#include "no_lighting_passes.inl"

static void VerifyPasses(const BSShaderNoLighting& shader)
{
    // PC 0x00bc77e0, in order of the 30 CreateD3DPass calls. The two
    // constant index lists come from loads at this+0xe4 and this+0x154.
    static constexpr unsigned vertex[] = {
        0,2,1,3, 4,6,5,7, 8,10,9,11, 12,14,13,15, 16,17,16,17,18,19, 20,21,22,23,24,25,26,27
    };
    static constexpr unsigned pixel[] = {
        0,2,1,4, 0,2,1,4, 0,2,1,4, 0,2,1,4, 2,2,3,3,2,2, 5,6,5,6,5,6,5,6
    };
    unsigned vertexRefs[28]{}, pixelRefs[7]{};
    for (unsigned i = 0; i < 30; ++i)
    {
        auto check = [i](bool ok, const char* field) {
            if (!ok)
            {
                std::fprintf(stderr, "NoLighting slot %u: incorrect %s\n", i, field);
                std::abort();
            }
        };
        const auto* pass = shader.spRenderPass[i].m_pObject;
        check(pass && pass->m_uiRefCount == 1 && pass->m_bRendererOwned, "pass ownership");
        for (unsigned j = 0; j < i; ++j)
            check(pass != shader.spRenderPass[j].m_pObject, "pass identity");
        check(pass->m_spVertexShader.m_pObject == shader.m_spTreeVertexShader[vertex[i]].m_pObject, "vertex program");
        check(pass->m_spPixelShader.m_pObject == shader.m_spPixelShaderVariants[pixel[i]].m_pObject, "pixel program");
        ++vertexRefs[vertex[i]];
        ++pixelRefs[pixel[i]];

        const bool textured = pixel[i] == 0 || pixel[i] == 2 || pixel[i] == 3 || pixel[i] == 6;
        check(pass->m_uiStageCount == unsigned(textured) &&
              pass->m_kStages.m_usESize == pass->m_uiStageCount, "stage count");
        if (textured)
        {
            const auto* stage = pass->m_kStages.m_pBase[0].m_pObject;
            check(stage && !stage->m_uiStage && stage->m_uiRefCount == 1 && stage->m_bPooled &&
                  stage->m_pTextureState, "stage ownership");
            const auto& sampler = stage->m_pTextureState->currentSamplers;
            check(sampler.count == 5 && sampler.values[0] == 3 && sampler.values[1] == 3 &&
                  sampler.values[2] == 3 && sampler.values[3] == 3 && sampler.values[4] == 2, "sampler");
        }
        const auto* group = pass->m_pkRenderStateGroup;
        check(group && group->savedCount == unsigned(i >= 22) && !group->ordinaryCount, "render state count");
        if (i >= 22)
            check(group->saved && group->saved->state == D3DRS_COLORWRITEENABLE &&
                  group->saved->value == (D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN), "saved color mask");
    }
    // Each resource also has a caller reference and a reference in the shader.
    for (unsigned i = 0; i < 28; ++i)
        assert(shader.m_spTreeVertexShader[i].m_pObject->m_uiRefCount == vertexRefs[i] + 2);
    for (unsigned i = 0; i < 7; ++i)
        assert(shader.m_spPixelShaderVariants[i].m_pObject->m_uiRefCount == pixelRefs[i] + 2);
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

    NiD3DVertexShader vertex[28];
    NiD3DPixelShader pixel[7];
    for (auto& v : vertex)
        v.IncRefCount();
    for (auto& p : pixel)
        p.IncRefCount();
    {
        BSShaderNoLighting shader;
        for (unsigned i = 0; i < 28; ++i)
            shader.m_spTreeVertexShader[i] = &vertex[i];
        for (unsigned i = 0; i < 7; ++i)
            shader.m_spPixelShaderVariants[i] = &pixel[i];
        for (unsigned cycle = 0; cycle < 3; ++cycle)
        {
            assert(shader.LoadStagesAndPasses());
            VerifyPasses(shader);
        }
    }
    for (auto& v : vertex)
        assert(v.m_uiRefCount == 1);
    for (auto& p : pixel)
        assert(p.m_uiRefCount == 1);
    assert(DAT_0126f72c->available == 56 && DAT_0126f718->available == 56);
    assert(DAT_0126f6cc->available == 24);

    ClearSpawnedObject();
    DestroyStagePool();
    NiD3DTextureStageGroup_ShutdownPools();
    NiD3DRenderStateGroup_ShutdownPools();
    std::puts("PASS: Win32 NoLighting, 3 x 30 shader pairs, 18 stages, 8 saved masks, replacement and release.");
    return 0;
}
