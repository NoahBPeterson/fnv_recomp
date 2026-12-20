#pragma once

#include "../../include/BSShader.h"
#include "../../include/NiD3DPass.h"
#include "../../include/BSRenderStateGroup.h"
#include "lighting30shader_masks.h"

class Lighting30ShaderProperty;
class NiD3DShaderConstantMap;
class NiGeometryBufferData;

// pdb: class Lighting30Shader, size 0xa4, bases: BSShader, 14 members
class Lighting30Shader : public BSShader
{
  public:
    virtual void UpdateDiffuseNormalStages(unsigned int, Lighting30ShaderProperty*);
    virtual void UpdatePassTextureStages(unsigned int, Lighting30ShaderProperty*);
    virtual void SetRenderStatesForPass(unsigned int, Lighting30ShaderProperty*);
    virtual void InitializeShaderData();
    virtual void InitializeVertexShader();
    virtual void InitializePixelShader();
    virtual bool ConfigureShaderPass();
    NiPointer<NiD3DShaderConstantMap> m_spFillColorConstantMap;
    NiPointer<NiD3DShaderConstantMap> spTexEffectVConstantMap; // src: XBOX_RETAIL_PDB +0x70 (old: m_spFogConstantMap)
    NiPointer<NiD3DShaderConstantMap> spDefaultPixelConstantMap; // src: XBOX_RETAIL_PDB +0x74 (old: m_spFirstPassConstantMap)
    NiPointer<NiD3DShaderConstantMap> m_spSecondPassConstantMap;
    NiPointer<NiDX9ShaderDeclaration> m_pVertexDeclaration1;
    NiPointer<NiDX9ShaderDeclaration> m_pVertexDeclaration2;
    NiPointer<NiDX9ShaderDeclaration> m_pVertexDeclaration3;
    NiPointer<NiDX9ShaderDeclaration> m_pVertexDeclaration4;
    NiPointer<NiDX9ShaderDeclaration> m_pVertexDeclaration5;
    NiPointer<NiDX9ShaderDeclaration> m_pVertexDeclaration6;
    NiPointer<NiDX9ShaderDeclaration> m_pVertexDeclaration7;
    NiPointer<NiDX9ShaderDeclaration> m_pVertexDeclaration8;
    NiGeometryBufferData* m_pGeometryBufferData;
    unsigned int m_uiShaderOptions;
    Lighting30Shader(NiDX9ShaderDeclaration*, NiDX9ShaderDeclaration*, NiDX9ShaderDeclaration*,
                     NiDX9ShaderDeclaration*);
    ~Lighting30Shader() override;
    const NiRTTI* GetRTTI() const override;
    static void InvalidateShaderConstants();
    void InitShaderConstants() override;
    void Reinitialize() override;
    bool Initialize() override;
    void ClearAllTextureStages() override;
    void SetRenderPass(unsigned pass) override;
    void RecreateRendererData() override;
    void SetBlendAlpha(NiPropertyState*) override;
    void PostRenderSetup(NiPropertyState*) override;
    void Func_63(unsigned pass) override; // SetupPassConstants
    NiDX9ShaderDeclaration* GetShaderDeclaration(NiGeometry*, BSShaderProperty*) override;
    unsigned int SetupTransformationsAlt(NiGeometry*, const NiSkinInstance*, const NiSkinPartition::Partition*,
        NiGeometryBufferData*, const NiPropertyState*, const NiDynamicEffectState*, const NiTransform&,
        const NiBound&) override;
    void SetupTextures(NiPropertyState*) override;
    NiD3DPass* SelectPass(unsigned pass);
    NiD3DPass* SetupPass(unsigned pass, Lighting30ShaderProperty*);
    static void SetTextureMode(BeamStage*, Lighting30ShaderProperty*);
    void SetupTextureStages(Lighting30ShaderProperty*, NiD3DPass*);
    void ApplyTextureStages(Lighting30ShaderProperty*, NiD3DPass*);
    void PresetStages();
    void BuildPerPassConstantMaps();
};

namespace Lighting30 {
// PC 01200ec0: one owned pass handle per mask pair, including 102 and 103.
extern NiPointer<NiD3DPass> passes[PassCount];
void ResetPasses();
}

inline void NiD3DPass::IncRefCount() { ++m_uiRefCount; }
inline void NiD3DPass::SetRenderState(unsigned key, unsigned value, bool save)
{
    if (!m_pkRenderStateGroup)
        m_pkRenderStateGroup = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    m_pkRenderStateGroup->SetRenderState(key, value, save);
}
inline void NiD3DPass::DecRefCount()
{
    if (--m_uiRefCount == 0)
        DestroyPass();
}

#ifndef _WIN64
static_assert(sizeof(Lighting30Shader) == 0xa4, "Lighting30 PC size");
static_assert(offsetof(Lighting30Shader, m_spFillColorConstantMap) == 0x6c, "Shared pixel map");
static_assert(offsetof(Lighting30Shader, spTexEffectVConstantMap) == 0x70, "Shared vertex map");
static_assert(offsetof(NiD3DPass, m_uiRefCount) == 0x64, "Pass pool references");
static_assert(sizeof(Lighting30::passes) == 0x1c0, "112 PC render pass handles");
#endif
