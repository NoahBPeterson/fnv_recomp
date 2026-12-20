#pragma once

#include <stddef.h>
#include "NiTMallocInterface.h"
#include "NiTPrimitiveArray.h"

class GraphicsRenderer;
class ImageSpaceEffectParam;
class ImageSpaceManager;
class ImageSpaceTexture;
class NiObject;

// PC ImageSpaceEffect: the pass graph and its child texture bindings use the same layout.
class ImageSpaceEffect
{
  public:
    virtual ~ImageSpaceEffect();
    virtual void Render(NiObject*, GraphicsRenderer*, ImageSpaceEffectParam*, bool);
    virtual void Setup(ImageSpaceManager*, ImageSpaceEffectParam*);
    virtual void Shutdown();
    virtual void BorrowTextures(ImageSpaceEffectParam*);
    virtual void ReturnTextures();
    virtual bool IsActive();
    virtual bool UpdateParams(ImageSpaceEffectParam*);

    bool bIsActive;
    bool bParamsChanged;
    NiTPrimitiveArray<ImageSpaceEffect*> pEffectList;
    NiTPrimitiveArray<ImageSpaceEffectParam*> pEffectParamList;
    NiTPrimitiveArray<ImageSpaceTexture*> pTextures;
    struct EffectInput
    {
        int iTexIndex;
        int iFilterMode;
    };
    NiTPrimitiveArray<EffectInput*> pEffectInputs;
    NiTPrimitiveArray<int> pEffectOutput;

    void SetEffectAt(int, ImageSpaceEffect*, ImageSpaceEffectParam*, int);
    void SetEffectParamAt(int index, int texture, int filter);
    void SetArrayEntry(int, int, int, int, int);
    void SetThreeInputs(unsigned int, int, int, int, int, int, int);
    void SetEntryRanges(unsigned int, int, int, int, int, int, int, int, int);
    void SetTexture(unsigned int index, ImageSpaceTexture* texture, unsigned int filter);
    void ProcessItems(NiObject*, GraphicsRenderer*, ImageSpaceEffectParam*, bool);
    void SetTextureArraySize(int aiCount);
    void SetEffectParams(unsigned int uiIndex);
};

static_assert(sizeof(ImageSpaceEffect::EffectInput) == 8, "texture/filter pair");
#ifndef _WIN64
static_assert(sizeof(ImageSpaceEffect) == 0x58, "PC effect size");
static_assert(offsetof(ImageSpaceEffect, pEffectList) == 0x08, "PC child effects");
static_assert(offsetof(ImageSpaceEffect, pEffectParamList) == 0x18, "PC parameters");
static_assert(offsetof(ImageSpaceEffect, pTextures) == 0x28, "PC texture slots");
static_assert(offsetof(ImageSpaceEffect, pEffectInputs) == 0x38, "PC input pairs");
static_assert(offsetof(ImageSpaceEffect, pEffectOutput) == 0x48, "PC output indices");
#endif
