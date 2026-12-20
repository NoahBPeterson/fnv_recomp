
// src/bsshader/imagespaceeffectwaterfft.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/bsshader/imagespaceeffectwaterfft.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../include/MemoryManager.h"
#include "../../include/NiRenderer.h"
#include "../../include/NiRenderTargetGroup.h"
#include "../../include/ImageSpaceTexture.h"
#include "imagespaceeffect_setup.h"

struct ImageSpaceTextureSet
{
    char _0[0x58];
    ImageSpaceTexture m_kTextureSlot0;
    ImageSpaceTexture m_kTextureSlot1;
    ImageSpaceTexture m_kTextureSlot2;
    ImageSpaceTexture m_kTextureSlot3;
    ImageSpaceTexture m_kTextureSlot4;
    char _5[0x10];
    bool m_bHeaderParsed;
    void ImageSpaceEffectWaterFFT_FreeUpTextureMemory();
};

// @fnv 0x00ba1250
// src: COMMUNITY 0x00ba1250
// pdb: ImageSpaceEffectWaterFFT::FreeUpTextureMemory | ImageSpaceEffectWaterFFT.obj | retail, upstream name already matches, high
void ImageSpaceTextureSet::ImageSpaceEffectWaterFFT_FreeUpTextureMemory()
{
    if (m_kTextureSlot2.GetTexture())
        m_kTextureSlot2.AddRenderedTexture();
    if (m_kTextureSlot3.GetTexture())
        m_kTextureSlot3.AddRenderedTexture();
    if (m_kTextureSlot0.GetTexture())
        m_kTextureSlot0.AddRenderedTexture();
    if (m_kTextureSlot1.GetTexture())
        m_kTextureSlot1.AddRenderedTexture();
    if (m_kTextureSlot4.GetTexture())
        m_kTextureSlot4.AddRenderedTexture();
    m_bHeaderParsed = false;
}

extern NiRenderer* DAT_011f9508;

extern const float DAT_011add48[16];
extern float DAT_012023e0;
extern float DAT_01013d84;
extern float DAT_01013974;

struct FourPassEffect : ImageSpaceEffect
{
    void SetupShaderPasses(ImageSpaceManager* manager, int unused);
};

// Configures four shader passes with textures and parameters from src, using the default render target dimensions for inverse scale factors.
// @fnv 0x00bd6bb0
void FourPassEffect::SetupShaderPasses(ImageSpaceManager* manager, int unused)
{
    SetTextureArraySize(4);
    float width = DAT_011f9508->GetDefaultRT()->Unk_23(0);
    float height = reinterpret_cast<unsigned int>(DAT_011f9508->GetDefaultRT()->vf36(0));
    {
        ImageSpaceShaderParam* param = new ImageSpaceShaderParam;
        param->AllocateShaderConstants(0, 0x18);
        param->CopyParamData(3, DAT_011add48, 0x40);
        param->SetShaderConstantVector4(2, 1.0f / width, 1.0f / height, 0.0f, 0.0f);
        param->m_bTextureFlags[1] = false;
        SetEffectAt(0, manager->GetEffect(65), param, 2);
        pEffectParamList.SetAt(0, param);
    }
    SetEffectParamAt(0, 1, 1);
    pEffectParamList.SetAt(1, 0);
    SetArrayEntry(1, 2, 3, 0, 0);
    SetEffectAt(1, manager->GetEffect(18), 0, 2);
    {
        ImageSpaceShaderParam* param = new ImageSpaceShaderParam;
        param->AllocateShaderConstants(0, 3);
        param->SetShaderConstantVector4(0, 1.0f, DAT_01013974, DAT_01013d84, DAT_012023e0);
        param->m_bTextureFlags[2] = false;
        pEffectParamList.SetAt(2, param);
        SetThreeInputs(2, 1, 2, 4, 0, 1, 0);
        SetEffectAt(2, manager->GetEffect(51), param, 0);
    }
    {
        ImageSpaceShaderParam* param = new ImageSpaceShaderParam;
        param->AllocateShaderConstants(0, 4);
        param->SetShaderConstantVector4(0, 1.0f, DAT_01013974, DAT_01013d84, DAT_012023e0);
        param->m_bTextureFlags[2] = false;
        pEffectParamList.SetAt(3, param);
        SetEntryRanges(3, 1, 2, 4, 5, 0, 1, 0, 0);
        SetEffectAt(3, manager->GetEffect(52), param, 0);
    }
}
