#pragma once

#include "ImageSpaceEffect.h"
#include "ImageSpaceTexture.h"
#include "ImageSpaceWaterFFT.h"

// The pass graph, spectrum builder and DX9 utility uploads share this object.
class ImageSpaceEffectWaterFFT : public ImageSpaceEffect
{
public:
    ImageSpaceTexture s58, s68, s78, s88, s98;
    float** weightsA;
    float** weightsB;
    float m_b0, m_b4;
    bool m_b8;

    void InitializeUtilityBuffers();                 // BA26F0
    void AllocateStorage();                          // BA2590
    void FillWaterUtilityBuffers();                  // BA20E0
    void FillWaterUtilityTextures(bool* first);      // BA1F20
    void FillFFTUtilityTextures(int size, int log2); // BA1AC0
    void Render(NiObject*, GraphicsRenderer*, ImageSpaceEffectParam*, bool) override;
};

#if defined(_M_IX86)
static_assert(offsetof(ImageSpaceEffectWaterFFT, s58) == 0x58);
static_assert(offsetof(ImageSpaceEffectWaterFFT, s88) == 0x88);
static_assert(offsetof(ImageSpaceEffectWaterFFT, weightsA) == 0xa8);
static_assert(offsetof(ImageSpaceEffectWaterFFT, weightsB) == 0xac);
static_assert(offsetof(ImageSpaceEffectWaterFFT, m_b8) == 0xb8);
#endif
