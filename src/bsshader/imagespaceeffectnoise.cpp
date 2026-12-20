// bsshader/imagespaceeffectnoise.cpp: free functions (2 functions)

#include "../../include/ImageSpaceEffectParam.h"
#include "../../include/ImageSpaceManager.h"
#include "../../include/NiTMallocInterface.h"
#include "../../include/NiTPrimitiveArray.h"
#include "imagespaceeffectnoise_decls.h"

// @fnv 0x00c05180
void NoiseImageSpaceEffect::Setup(ImageSpaceManager* manager, ImageSpaceEffectParam*)
{
    SetTextureArraySize(1);
    pTextures.SetSize(2);
    ImageSpaceShaderParam* shader = new ImageSpaceShaderParam;
    shader->AllocateShaderConstants(0, 4);
    pEffectParamList.SetAt(0, shader);
    SetEffectParamAt(0, 1, 0);
    SetEffectAt(0, manager->GetEffect(50), shader, 0);
}

// @fnv 0x00ba3b10
void ImageSpaceEffect::SetEffectParamAt(int index, int texture, int filter)
{
    auto* input = static_cast<EffectInput*>(g_memoryManager.Allocate(sizeof(EffectInput)));
    input->iTexIndex = texture;
    input->iFilterMode = filter;
    pEffectInputs.SetAt(index, input);
}
