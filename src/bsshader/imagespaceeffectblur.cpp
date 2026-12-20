#include "imagespaceeffectblur_decls.h"

// 011ADBC8: one header row and the fifteen mutable offset/weight rows.
ImageSpaceBlurTable g_imageSpaceBlurTable = {
    256, 1.0f, 1.0f, 1.0f,
    {
        { -7.0f, -7.0f, 0.0f, 0.0f },
        { -6.0f, -6.0f, 0.0f, 0.0f },
        { -5.0f, -5.0f, 0.0f, 0.0f },
        { -4.0f, -4.0f, 0.0f, 0.0f },
        { -3.0f, -3.0f, 0.0f, 0.0f },
        { -2.0f, -2.0f, 0.0f, 0.0f },
        { -1.0f, -1.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f, 0.0f },
        { 1.0f, 1.0f, 0.0f, 0.0f },
        { 2.0f, 2.0f, 0.0f, 0.0f },
        { 3.0f, 3.0f, 0.0f, 0.0f },
        { 4.0f, 4.0f, 0.0f, 0.0f },
        { 5.0f, 5.0f, 0.0f, 0.0f },
        { 6.0f, 6.0f, 0.0f, 0.0f },
        { 7.0f, 7.0f, 0.0f, 0.0f },
    }
};

// @fnv 0x00ba46c0
void ImageSpaceEffectBlur::Setup(ImageSpaceManager* manager, ImageSpaceEffectParam*)
{
    SetTextureArraySize(2);
    pTextures.SetSize(brightPass ? 4 : 3);
    const int index = radius - 1;
    const float* data = g_imageSpaceBlurTable.SetupData(radius);
    const unsigned int bytes = ImageSpaceBlurTable::SetupBytes(radius);
    const int first = brightPass ? ImageSpaceManager__ImageSpaceEffectEnum_EFFECT_SHADER_BRIGHTPASS_BLUR_START
                                 : ImageSpaceManager__ImageSpaceEffectEnum_EFFECT_SHADER_BLUR_START;
    ImageSpaceShaderParam* firstParam = new ImageSpaceShaderParam;
    firstParam->AllocateShaderConstants(0, 18);
    firstParam->CopyParamData(1, data, bytes);
    firstParam->SetBlurClearMode();
    pEffectParamList.SetAt(0, firstParam);
    if (brightPass)
        SetArrayEntry(0, 1, 3, 0, 0);
    else
        SetEffectParamAt(0, 1, 0);
    SetEffectAt(0, manager->GetEffect(index + first), firstParam, 2);

    ImageSpaceShaderParam* secondParam = new ImageSpaceShaderParam;
    secondParam->AllocateShaderConstants(0, 18);
    secondParam->CopyParamData(1, data, bytes);
    secondParam->SetBlurClearMode();
    pEffectParamList.SetAt(1, secondParam);
    SetEffectParamAt(1, 2, 0);
    SetEffectAt(1, manager->GetEffect(index + ImageSpaceManager__ImageSpaceEffectEnum_EFFECT_SHADER_BLUR_START), secondParam, 0);
}

// Initializes the blur effect's shader params, texture slots and effect param list entries from the manager's effects 45, 19 and 46.
// @fnv 0x00c054c0
void ImageSpaceEffectFourTexturePass::Setup(ImageSpaceManager* manager, ImageSpaceEffectParam* param)
{
    SetTextureArraySize(3);
    pTextures.SetSize(4);

    {
        ImageSpaceShaderParam* first = new ImageSpaceShaderParam;
        first->AllocateShaderConstants(0, 1);
        first->SetShaderConstantVector4(0, 0.0f, DAT_011ae6c8, DAT_011ae6cc, 0.0f);
        ImageSpaceEffectParam* effectParam = first;
        pEffectParamList.SetAt(0, effectParam);
        SetEffectParamAt(0, 1, 1);

        SetEffectAt(0, manager->GetEffect(45), first, 2);
        first = 0;
        ImageSpaceEffectParam* nullEffectParam = first;
        pEffectParamList.SetAt(1, nullEffectParam);
        SetArrayEntry(1, 2, 3, NiTexturingProperty::FILTER_NEAREST, NiTexturingProperty::FILTER_NEAREST);

        SetEffectAt(1, manager->GetEffect(19), first, 2);
    }
    ImageSpaceShaderParam* second = new ImageSpaceShaderParam;
    second->AllocateShaderConstants(0, 1);
    second->m_bTextureFlags[2] = false;
    second->SetShaderConstantVector4(0, 1.0f, 1.0f, 1.0f, 1.0f);
    ImageSpaceEffectParam* effectParam = second;
    pEffectParamList.SetAt(2, effectParam);
    SetArrayEntry(2, 2, 1, NiTexturingProperty::FILTER_BILERP, NiTexturingProperty::FILTER_NEAREST);

    SetEffectAt(2, manager->GetEffect(46), second, 0);
}
