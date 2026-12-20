
// src/bsshader/imagespaceeffectvolumetricfog.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/bsshader/imagespaceeffectvolumetricfog.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "imagespaceeffect_setup.h"

struct FUN_00c05780_class : ImageSpaceEffect
{
    void InitShaderEffect(ImageSpaceManager* manager, void* unused);
};

// @fnv 0x00c05780
void FUN_00c05780_class::InitShaderEffect(ImageSpaceManager* manager, void* unused)
{
    SetTextureArraySize(1);
    pTextures.SetSize(2);
    ImageSpaceShaderParam* param = new ImageSpaceShaderParam();
    param->AllocateShaderConstants(0, 1);
    param->SetShaderConstantVector4(0, 1.0f, 1.0f, 1.0f, 1.0f);
    pEffectParamList.SetAt(0, param);
    SetArrayEntry(0, 1, -1, 1, 0);
    SetEffectAt(0, manager->GetEffect(42), param, 0);
}
