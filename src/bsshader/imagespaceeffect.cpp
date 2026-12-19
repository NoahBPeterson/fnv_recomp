
// src/bsshader/imagespaceeffect.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/bsshader/imagespaceeffect.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#define FNV64_NITARRAY_INLINE_BODIES
#include "../../include/ImageSpaceEffect.h"
#include "../../include/ImageSpaceTexture.h"
#include "fnv_native_tes_array.inl"

#ifndef _WIN64
static_assert(offsetof(ImageSpaceTexture, iFilterMode) == 8, "PC texture filter");
#endif

namespace
{
template<unsigned int Count>
void SetInputs(ImageSpaceEffect& effect, unsigned int index,
               const ImageSpaceEffect::EffectInput (&inputs)[Count])
{
    using Input = ImageSpaceEffect::EffectInput;
    auto* block = static_cast<Input*>(g_memoryManager.Game_DoHeapAlloc(sizeof(inputs)));
    for (unsigned int i = 0; i < Count; ++i)
        block[i] = inputs[i];
    effect.pEffectInputs.SetAt(index, block);
}
}

// Stores the effect, its parameter and output index into the three arrays at the given effect index.
// @fnv 0x00ba3c70
// pdb: ImageSpaceEffect::SetEffect | ImageSpaceEffect.obj | retail, call graph (shared callers), high
// pdb params: aiEffectIndex, apEffect, apParam, aiOutput
void ImageSpaceEffect::SetEffectAt(int aiEffectIndex, ImageSpaceEffect* apEffect, ImageSpaceEffectParam* apParam,
                                     int aiOutput)
{
    pEffectList.SetAt(aiEffectIndex, apEffect);
    pEffectParamList.SetAt(aiEffectIndex, apParam);
    pEffectOutput.SetAt(aiEffectIndex, aiOutput);
}

// Inputs precede filters in the argument list but are interleaved in the block.
// @fnv 0x00ba3b50
// pdb: ImageSpaceEffect::SetEffectInputs | ImageSpaceEffect.obj | retail, object-file run extension, low
// pdb note: debug build links it to ImageSpaceManager::GetEffect
// pdb params: aiEffectIndex, aiInput1, aiFilterMode1
// pdb locals: piinputtex
void ImageSpaceEffect::SetArrayEntry(int uiIndex, int a2, int a3, int a4, int a5)
{
    const EffectInput inputs[] = {{a2, a4}, {a3, a5}};
    SetInputs(*this, uiIndex, inputs);
}

// Sets the child-effect, parameter, input and output array capacities to count.
// @fnv 0x00ba3f90
// pdb: ImageSpaceEffect::SetEffectCount | ImageSpaceEffect.obj | retail, call graph, high
// pdb params: aiCount
void ImageSpaceEffect::SetTextureArraySize(int aiCount)
{
    pEffectList.SetSize(aiCount);
    pEffectParamList.SetSize(aiCount);
    pEffectInputs.SetSize(aiCount);
    pEffectOutput.SetSize(aiCount);
}

// @fnv 0x00ba3ba0
// pdb: ImageSpaceEffect::SetEffectInputs | ImageSpaceEffect.obj | retail, object-file run extension, low
// pdb params: aiEffectIndex, aiInput1, aiFilterMode1
// pdb locals: piinputtex
void ImageSpaceEffect::SetThreeInputs(unsigned int auiIndex, int aiValue0, int aiValue1, int aiValue2, int aiValue3, int aiValue4,
                          int aiValue5)
{
    const EffectInput inputs[] = {{aiValue0, aiValue3}, {aiValue1, aiValue4}, {aiValue2, aiValue5}};
    SetInputs(*this, auiIndex, inputs);
}

// @fnv 0x00ba3cb0
// pdb: ImageSpaceEffect::SetTexture | ImageSpaceEffect.obj | retail, call graph, low
// pdb params: aiIndex, apTex, aiFilterMode
void ImageSpaceEffect::SetTexture(unsigned int index, ImageSpaceTexture* texture, unsigned int filter)
{
    pTextures.SetAt(index, texture);
    if (texture)
        texture->iFilterMode = static_cast<NiTexturingProperty::FilterMode>(filter);
}


// @fnv 0x00ba3c00
// pdb: ImageSpaceEffect::SetEffectInputs | ImageSpaceEffect.obj | retail, object-file run extension, low
// pdb params: aiEffectIndex, aiInput1, aiFilterMode1
// pdb locals: piinputtex
void ImageSpaceEffect::SetEntryRanges(unsigned int uiIndex, int iStart0, int iStart1, int iStart2, int iStart3, int iEnd0,
                                   int iEnd1, int iEnd2, int iEnd3)
{
    const EffectInput inputs[] = {{iStart0, iEnd0}, {iStart1, iEnd1}, {iStart2, iEnd2}, {iStart3, iEnd3}};
    SetInputs(*this, uiIndex, inputs);
}

// @fnv 0x00ba3f20
void ImageSpaceEffect::ProcessItems(NiObject* geometry, GraphicsRenderer* renderer,
                                    ImageSpaceEffectParam* params, bool finalPass)
{
    BorrowTextures(params);
    for (unsigned int i = 0; i < pEffectList.GetSize(); ++i)
    {
        SetEffectParams(i);
        UpdateParams(params);
        pEffectList.GetAt(i)->Render(geometry, renderer, pEffectParamList.GetAt(i), finalPass);
    }
    ReturnTextures();
}

// Bind the inputs first. The output always occupies slot zero and resets its filter.
// @fnv 0x00ba3e30
// pdb: ImageSpaceEffect::ApplyEffectTextures | ImageSpaceEffect.obj | retail, call graph (shared callers), low
// pdb params: aiEffectIndex
// pdb locals: itexturecount, ioutput, piinputs, peffect, i
void ImageSpaceEffect::SetEffectParams(unsigned int uiEffectIndex)
{
    ImageSpaceEffect* pkEffect = pEffectList.GetAt(uiEffectIndex);
    int iCount = pkEffect->pTextures.GetAllocatedSize();
    EffectInput* pkInputs = pEffectInputs.GetAt(uiEffectIndex);
    int iOutputIndex = pEffectOutput.GetAt(uiEffectIndex);

    for (int i = 1; i < iCount; i++)
    {
        EffectInput* pkInput = &pkInputs[i - 1];
        int iParam = pkInput->iTexIndex;
        if (iParam >= 0)
        {
            pkEffect->SetTexture(i, pTextures.GetAt(iParam), pkInput->iFilterMode);
        }
    }

    pkEffect->SetTexture(0, pTextures.GetAt(iOutputIndex), 0);
}
