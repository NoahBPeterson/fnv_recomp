
// src/bsshader/imagespacetexture_o2_variant.cpp - flag-variant unit created 2026-10-17 by flag_variants.py for src/bsshader/imagespacetexture.cpp functions whose prologue its flags cannot
// produce (frameless code in an /Od unit). Declarations copied from that unit's skeleton; move the functions to their real unit once identified.

#define FNV64_NIPOINTER_INLINE_BODIES
#include "imagespacetexture_decls.h"
#include "imagespaceshaderparam_types_ImageSpaceShaderParam.h"
#include "../../include/ImageSpaceTexture.h"
#include "../../include/ImageSpaceWaterFFT.h"
#include "../../include/BSRenderedTexture.h"
#include "../../include/NiRenderedTexture.h"
#include "../../include/NiRenderer.h"
#include "../../include/ImageSpaceEffect.h"

// @fnv 0x00ba3770
BSRenderedTexture* ImageSpaceTexture::GetRenderedTexture() const
{
    return bIsRenderedTexture ? static_cast<BSRenderedTexture*>(pTexture.m_pObject) : nullptr;
}

BSRenderedTexture* ImageSpaceTexture::ImageSpaceTexture_GetRenderedTexture()
{
    return GetRenderedTexture();
}

// @fnv 0x00ba3780
NiTexture* ImageSpaceTexture::GetTexture() const
{
    if (!bIsRenderedTexture)
        return static_cast<NiTexture*>(pTexture.m_pObject);

    // 004BC320 accepts an empty owner. Test it here, before the member call.
    auto* rendered = GetRenderedTexture();
    return rendered ? rendered->GetTexture(0) : nullptr;
}

NiTexture* ImageSpaceTexture::GetTexture()
{
    return static_cast<const ImageSpaceTexture*>(this)->GetTexture();
}

// @fnv 0x00ba37f0
void ImageSpaceTexture::SetTexture(NiTexture* texture)
{
    pTexture = texture;
    bIsRenderedTexture = false;
}

// @fnv 0x00ba37a0
void ImageSpaceTexture::ImageSpaceTexture_SetTexture(BSRenderedTexture* texture)
{
    pTexture = texture;
    bIsRenderedTexture = true;
}

// @fnv 0x00ba38b0
void ImageSpaceTexture::ImageSpaceTexture_ClearTexture()
{
    pTexture = static_cast<NiObject*>(nullptr);
    bIsRenderedTexture = false;
    iFilterMode = NiTexturingProperty::FILTER_NEAREST;
    iClampMode = NiTexturingProperty::CLAMP_S_CLAMP_T;
}

// @fnv 0x00ba3760
void ImageSpaceTexture::NiShader_SetImplementation(unsigned int mode)
{
    iClampMode = static_cast<NiTexturingProperty::ClampMode>(mode);
}

// @fnv 0x00ba3940
ImageSpaceTexture* ImageSpaceTexture::InitializeFields_00ba3940(ImageSpaceTexture* other)
{
    // Both slots keep their reference. Only one is responsible for returning
    // the borrowed target. Neither anisotropy nor clamp state travels with it.
    bIsRenderedTexture = other->bIsRenderedTexture;
    bIsTextureBorrowed = other->bIsTextureBorrowed;
    pTexture = other->pTexture;
    iFilterMode = other->iFilterMode;
    other->bIsTextureBorrowed = false;
    return this;
}

struct BeamStage
{
    char _0[8];
    void* m_8;
    void ApplyPairToState(unsigned int);
    void NiD3DTextureStage_SetFilterMode(unsigned int);
};
struct UnkBA38F0
{
    unsigned char m_iWordAt00;
    bool m_cByteAtOffset1;
    unsigned char m_auiShapeKeys[2];
    UnkBA38F0* volatile m_iWordAt04;
    unsigned int m_8;
    unsigned int m_C;
    void ImageSpaceTexture_SetupTexture(BeamStage*);
};
// @fnv 0x00ba38f0
// src: COMMUNITY 0x00ba38f0
// pdb: ImageSpaceTexture::ApplyToStage | ImageSpaceTexture.obj | debug, object-file run extension, low
// pdb params: apStage
void UnkBA38F0::ImageSpaceTexture_SetupTexture(BeamStage* pkStage)
{
    UnkBA38F0* pThis = this;
    pkStage->ApplyPairToState(pThis->m_C);
    pkStage->NiD3DTextureStage_SetFilterMode(pThis->m_8);
    if (pThis->m_cByteAtOffset1)
    {
        auto* target = reinterpret_cast<BSRenderedTexture*>(pThis->m_iWordAt04);
        pkStage->m_8 = target ? target->GetTexture(0) : nullptr;
    }
    else
    {
        pThis = pThis->m_iWordAt04;
        pkStage->m_8 = pThis;
    }
}

// @fnv 0x00ba39a0
void ImageSpaceTexture::ImageSpaceTexture_ReturnRenderedTexture()
{
    if (!bIsTextureBorrowed)
        return;
    bIsTextureBorrowed = false;
    DAT_011f91a8->AddRenderedTexture(GetRenderedTexture());
    ImageSpaceTexture_ClearTexture();
}

void ImageSpaceTexture::AddRenderedTexture()
{
    ImageSpaceTexture_ReturnRenderedTexture();
}

extern NiRenderer* DAT_011f9508;

// @fnv 0x00ba3840
void ImageSpaceTexture::ImageSpaceTexture_BorrowRenderedTexture(unsigned int type)
{
    auto* target = DAT_011f91a8->CreateRenderTargetTexture(DAT_011f9508, static_cast<int>(type), 0, nullptr, 0);
    ImageSpaceTexture_SetTexture(target);
    bIsTextureBorrowed = true;
}

void ImageSpaceTexture::CreateRenderTargetTexture(BSTextureManager::RenderTargetType type)
{
    ImageSpaceTexture_BorrowRenderedTexture(static_cast<unsigned int>(type));
}

// @fnv 0x00ba3a00
ImageSpaceTexture::~ImageSpaceTexture()
{
    if (bIsTextureBorrowed)
        ImageSpaceTexture_ReturnRenderedTexture();
    // The PC explicitly releases before running the smart pointer destructor.
    pTexture = static_cast<NiObject*>(nullptr);
}

#include "../../include/ImageSpaceEffectWaterFFT.h"

#include "../../include/AutoMemContext.h"

struct ImageSpaceOwner
{
    int unk000;
    int unk004;
    int unk008;
    int unk00c;
    int unk010;
    int unk014;
    int unk018;
    int unk01c;
    int unk020;
    int unk024;
    int unk028;
    int unk02c;
    int unk030;
    int unk034;
    int unk038;
    int unk03c;
    int unk040;
    int unk044;
    int unk048;
    int unk04c;
    int unk050;
    int unk054;
    int unk058;
    int unk05c;
    int unk060;
    int unk064;
    int unk068;
    int unk06c;
    int unk070;
    int unk074;
    int unk078;
    int unk07c;
    int unk080;
    int unk084;
    int unk088;
    int unk08c;
    int unk090;
    int unk094;
    int unk098;
    int unk09c;
    int unk0a0;
    int unk0a4;
    int unk0a8;
    int unk0ac;
    int unk0b0;
    int unk0b4;
    int unk0b8;
    int unk0bc;
    int unk0c0;
    int unk0c4;
    int unk0c8;
    int unk0cc;
    int unk0d0;
    int unk0d4;
    int unk0d8;
    int unk0dc;
    int unk0e0;
    int unk0e4;
    int unk0e8;
    int unk0ec;
    int unk0f0;
    int unk0f4;
    int unk0f8;
    int unk0fc;
    int unk100;
    int unk104;
    int unk108;
    int unk10c;
    int unk110;
    int unk114;
    int unk118;
    int unk11c;
    int unk120;
    int unk124;
    int unk128;
    int unk12c;
    int unk130;
    int unk134;
    int unk138;
    int unk13c;
    int unk140;
    int unk144;
    int unk148;
    int unk14c;
    int unk150;
    int unk154;
    int unk158;
    int unk15c;
    int unk160;
    int unk164;
    int unk168;
    int unk16c;
    int unk170;
    int unk174;
    int unk178;
    int unk17c;
    int unk180;
    int unk184;
    int unk188;
    int unk18c;
    int unk190;
    int unk194;
    int unk198;
    int unk19c;
    int unk1a0;
    int unk1a4;
    int unk1a8;
    int unk1ac;
    int unk1b0;
    int unk1b4;
    int unk1b8;
    int unk1bc;
    int unk1c0;
    int unk1c4;
    int unk1c8;
    int unk1cc;
    int unk1d0;
    int unk1d4;
    int unk1d8;
    int unk1dc;
    int unk1e0;
    int unk1e4;
    int unk1e8;
    int unk1ec;
    void* pGeom1f0;
    int unk1f4;
    void* pGeom1f8;
    bool bUseAlt;
    void ImageSpaceManager_RenderEffect_0(ImageSpaceEffect* shader, GraphicsRenderer* renderer, NiTexture* source,
                                         BSRenderedTexture* target, ImageSpaceEffectParam* params, bool endFrame);
};

// @fnv 0x00b8c980
// src: COMMUNITY 0x00b8c980
void ImageSpaceOwner::ImageSpaceManager_RenderEffect_0(ImageSpaceEffect* shader, GraphicsRenderer* renderer,
                                                       NiTexture* source, BSRenderedTexture* target,
                                                       ImageSpaceEffectParam* params, bool endFrame)
{
    ::AutoMemContext guard(0x27);
    ImageSpaceTexture input, output;
    input.SetTexture(source);
    output.ImageSpaceTexture_SetTexture(target);
    if (shader)
    {
        shader->SetTexture(0, &output, 0);
        shader->SetTexture(1, &input, 0);
        auto* geometry = static_cast<NiObject*>(bUseAlt ? pGeom1f8 : pGeom1f0);
        shader->Render(geometry, renderer, params, endFrame);
        shader->SetTexture(0, nullptr, 0);
        shader->SetTexture(1, nullptr, 0);
    }
}

// PC 0120004C..0120006F are in the zero-filled tail of the data section.
namespace WaterFFT
{
    float inverseResolution;
    int iterations;
    int resolution;
    bool usePassFive;
    bool highResolution;
    float timeScale;
    float amplitudeScale;
    float windDegrees;
    float windSpeed;
    ImageSpaceEffectWaterFFT* instance;

    // 00BA16AD..00BA1737, immediately after initializing the ten texture slots.
    void Initialize(ImageSpaceEffectWaterFFT* effect, float& phase, float& step)
    {
        windSpeed = 5.0f;
        instance = effect;
        windDegrees = 90.0f;
        amplitudeScale = 0.5f;
        timeScale = 1.0f;
        step = phase = 0.0f;
        resolution = highResolution ? 256 : 128;
        iterations = highResolution ? 8 : 7;
        usePassFive = true;
        inverseResolution = 1.0f / static_cast<float>(resolution);
    }
}

// @fnv 0x00ba26f0
void ImageSpaceEffectWaterFFT::InitializeUtilityBuffers()
{
    if (!s88.GetTexture())
        s88.ImageSpaceTexture_BorrowRenderedTexture(13);
    if (!s78.GetTexture())
        s78.ImageSpaceTexture_BorrowRenderedTexture(14);
    if (!s58.GetTexture())
        s58.ImageSpaceTexture_BorrowRenderedTexture(15);
    if (!s68.GetTexture())
        s68.ImageSpaceTexture_BorrowRenderedTexture(16);
    AllocateStorage();
}

// @fnv 0x00ba2760
// src: COMMUNITY 0x00ba2760
// pdb: ImageSpaceEffectWaterFFT::Render | ImageSpaceEffectWaterFFT.obj | retail, upstream name already matches, high
// pdb params: apGeometry, apRenderer, apParam, abEndFrame
// pdb locals: iLog2Resolution, pdst, pparam, pFourierSpectrum, psrc, peffect, tmpptr, i
void ImageSpaceEffectWaterFFT::Render(NiObject* apGeometry, GraphicsRenderer* apRenderer,
                                      ImageSpaceEffectParam* apParam, bool)
{
    if (!m_b8)
        InitializeUtilityBuffers();
    int count = WaterFFT::iterations;
    int j;
    if (bParamsChanged)
        bParamsChanged = UpdateParams(apParam);
    ImageSpaceTexture d;
    ImageSpaceTexture b;
    ImageSpaceTexture a;
    d.ImageSpaceTexture_BorrowRenderedTexture(7);
    a.ImageSpaceTexture_BorrowRenderedTexture(7);
    b.ImageSpaceTexture_BorrowRenderedTexture(7);
    ImageSpaceTexture c;
    auto* w = pEffectList.m_pBase[0];
    ImageSpaceShaderParam* tex = static_cast<ImageSpaceShaderParam*>(pEffectParamList.m_pBase[0]);
    tex->SetShaderConstantVector4(0, m_b0, 0.0f, 0.0f, 0.0f);
    w->SetTexture(0, &d, 0);
    w->SetTexture(1, &s68, 0);
    w->SetTexture(2, &s58, 0);
    w->Render(apGeometry, apRenderer, tex, true);
    w = pEffectList.m_pBase[3];
    tex = static_cast<ImageSpaceShaderParam*>(pEffectParamList.m_pBase[3]);
    w->SetTexture(0, &a, 0);
    w->SetTexture(1, &s88, 0);
    w->SetTexture(2, &d, 0);
    w->Render(apGeometry, apRenderer, tex, true);
    c.InitializeFields_00ba3940(&b);
    b.InitializeFields_00ba3940(&a);
    a.InitializeFields_00ba3940(&c);
    w = pEffectList.m_pBase[1];
    tex = static_cast<ImageSpaceShaderParam*>(pEffectParamList.m_pBase[1]);
    int i;
    for (i = 0; i < count; i++)
    {
        m_b4 = (float)(i * 0.0625 + 0.03125);
        tex->SetShaderConstantVector4(1, m_b4, WaterFFT::shaderScale, 0.0f, 0.0f);
        w->SetTexture(0, &a, 0);
        w->SetTexture(1, &s78, 0);
        w->SetTexture(2, &b, 0);
        w->Render(apGeometry, apRenderer, tex, true);
        c.InitializeFields_00ba3940(&b);
        b.InitializeFields_00ba3940(&a);
        a.InitializeFields_00ba3940(&c);
    }
    w = pEffectList.m_pBase[4];
    tex = static_cast<ImageSpaceShaderParam*>(pEffectParamList.m_pBase[4]);
    w->SetTexture(0, &a, 0);
    w->SetTexture(1, &s88, 0);
    w->SetTexture(2, &b, 0);
    w->Render(apGeometry, apRenderer, tex, true);
    c.InitializeFields_00ba3940(&b);
    b.InitializeFields_00ba3940(&a);
    a.InitializeFields_00ba3940(&c);
    w = pEffectList.m_pBase[2];
    ImageSpaceShaderParam* t2p = static_cast<ImageSpaceShaderParam*>(pEffectParamList.m_pBase[2]);
    for (j = 0; j < count; j++)
    {
        m_b4 = (float)(j * 0.0625 + 0.03125);
        t2p->SetShaderConstantVector4(1, m_b4, WaterFFT::shaderScale, 0.0f, 0.0f);
        if (j == count - 1)
            w->SetTexture(0, pTextures.m_pBase[1], 0);
        else
            w->SetTexture(0, &a, 0);
        w->SetTexture(1, &s78, 0);
        w->SetTexture(2, &b, 0);
        w->Render(apGeometry, apRenderer, t2p, true);
        if (j != count - 1)
        {
            c.InitializeFields_00ba3940(&b);
            b.InitializeFields_00ba3940(&a);
            a.InitializeFields_00ba3940(&c);
        }
    }
    if (WaterFFT::usePassFive)
    {
        w = pEffectList.m_pBase[5];
        tex = static_cast<ImageSpaceShaderParam*>(pEffectParamList.m_pBase[5]);
        tex->SetShaderConstantVector4(2, WaterFFT::inverseResolution, WaterFFT::shaderScale, 0.0f, 0.0f);
        w->SetTexture(0, pTextures.m_pBase[0], 0);
        w->SetTexture(1, pTextures.m_pBase[1], 0);
        w->Render(apGeometry, apRenderer, tex, true);
    }
    else
    {
        w = pEffectList.m_pBase[6];
        tex = static_cast<ImageSpaceShaderParam*>(pEffectParamList.m_pBase[6]);
        w->SetTexture(0, pTextures.m_pBase[0], 0);
        w->SetTexture(1, pTextures.m_pBase[1], 0);
        w->Render(apGeometry, apRenderer, tex, true);
    }
    if (d.GetTexture())
        d.ImageSpaceTexture_ReturnRenderedTexture();
    if (a.GetTexture())
        a.ImageSpaceTexture_ReturnRenderedTexture();
    if (b.GetTexture())
        b.ImageSpaceTexture_ReturnRenderedTexture();
}

struct TextureSlotB63
{
    int unk00;
    int unk04;
    ImageSpaceTexture* receiver;
};
struct TextureContainerB63
{
    int unk00;
    TextureSlotB63* node;
    void FUN_00ba3aa0(unsigned int index, void* item);
};
struct TextureOwnerB63
{
    int unk000;
    int unk004;
    int unk008;
    int unk00c;
    int unk010;
    int unk014;
    int unk018;
    int unk01c;
    int unk020;
    int unk024;
    int unk028;
    int unk02c;
    int unk030;
    int unk034;
    int unk038;
    int unk03c;
    int unk040;
    int unk044;
    int unk048;
    int unk04c;
    int unk050;
    int unk054;
    int unk058;
    int unk05c;
    int unk060;
    int unk064;
    int unk068;
    int unk06c;
    int unk070;
    int unk074;
    int unk078;
    int unk07c;
    int unk080;
    int unk084;
    int unk088;
    int unk08c;
    int unk090;
    TextureContainerB63 container;
    BSRenderedTexture* ImageSpaceShaderVolumetricFog_GetVolumetricFogTexture();
};
// @fnv 0x00b63c60
// src: COMMUNITY 0x00b63c60
// pdb: BSSimpleList<unsigned short>::AddTail | BSShaderAccumulator.obj | retail, object-file run extension, low
// pdb note: debug build links it to ImageSpaceShaderVolumetricFog::GetVolumetricFogTexture
// pdb params: item
// pdb locals: pkCur
BSRenderedTexture* TextureOwnerB63::ImageSpaceShaderVolumetricFog_GetVolumetricFogTexture()
{
    if (!container.node->receiver)
    {
        auto* created = new ImageSpaceTexture;
        container.FUN_00ba3aa0(2, &created);
    }
    if (!container.node->receiver->GetRenderedTexture())
    {
        auto* borrowed = DAT_011f91a8->CreateRenderTargetTexture(NiRenderer::ms_pRenderer, 32, 0, nullptr, 0);
        container.node->receiver->ImageSpaceTexture_SetTexture(borrowed);
    }
    return container.node->receiver->GetRenderedTexture();
}

struct TextureNodeB63D
{
    int unk00;
    int unk04;
    ImageSpaceTexture* texture;
};
struct TextureOwnerB63D
{
    int unk000;
    int unk004;
    int unk008;
    int unk00c;
    int unk010;
    int unk014;
    int unk018;
    int unk01c;
    int unk020;
    int unk024;
    int unk028;
    int unk02c;
    int unk030;
    int unk034;
    int unk038;
    int unk03c;
    int unk040;
    int unk044;
    int unk048;
    int unk04c;
    int unk050;
    int unk054;
    int unk058;
    int unk05c;
    int unk060;
    int unk064;
    int unk068;
    int unk06c;
    int unk070;
    int unk074;
    int unk078;
    int unk07c;
    int unk080;
    int unk084;
    int unk088;
    int unk08c;
    int unk090;
    int unk094;
    TextureNodeB63D* node;
    void ImageSpaceShaderVolumetricFog_ReturnVolumetricFogTexture();
};

// @fnv 0x00b63d10
// src: COMMUNITY 0x00b63d10
// pdb: ImageSpaceShaderVolumetricFog::ReturnVolumetricFogTexture | BSShaderAccumulator.obj | retail, upstream name already matches, high
void TextureOwnerB63D::ImageSpaceShaderVolumetricFog_ReturnVolumetricFogTexture()
{
    if (!node->texture || !node->texture->GetRenderedTexture())
        return;
    auto* manager = DAT_011f91a8;
    manager->AddRenderedTexture(node->texture->GetRenderedTexture());
    node->texture->ImageSpaceTexture_SetTexture(nullptr);
}
