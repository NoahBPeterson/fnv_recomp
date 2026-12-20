#include "imagespaceeffect_setup.h"
#include "../../include/ImageSpaceTexture.h"
#include "../../include/NiTexture.h"

class ImageSpaceEffectMap : public ImageSpaceEffect
{
public:
    void Setup(ImageSpaceManager*, ImageSpaceEffectParam*) override;
    bool UpdateParams(ImageSpaceEffectParam*) override;
};

// @fnv 0x00baa240
void ImageSpaceEffectMap::Setup(ImageSpaceManager* manager, ImageSpaceEffectParam*)
{
    SetTextureArraySize(1);
    pTextures.SetSize(2);
    auto* param = new ImageSpaceShaderParam;
    param->AllocateShaderConstants(0, 1);
    param->SetShaderConstantVector4(0, 1.0f, 1.0f, 1.0f, 1.0f);
    param->SetRenderState(0xa8, 0xf);
    pEffectParamList.SetAt(0, param);
    SetEffectParamAt(0, 1, 0);
    SetEffectAt(0, manager->GetEffect(48), param, 0);
}

// @fnv 0x00baa330
bool ImageSpaceEffectMap::UpdateParams(ImageSpaceEffectParam*)
{
    auto* param = static_cast<ImageSpaceShaderParam*>(pEffectParamList.m_pBase[0]);
    NiTexture* source = pTextures.m_pBase[1]->GetTexture();
    const float inverseHeight = 1.0f / static_cast<float>(source->GetHeight());
    const float inverseWidth = 1.0f / static_cast<float>(source->GetWidth());
    param->SetShaderConstantVector4(0, inverseWidth, inverseHeight, 0.0f, 0.0f);
    return true;
}
