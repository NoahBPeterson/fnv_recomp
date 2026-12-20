#pragma once

// The lowercase file in this directory is a separate legacy unit on Windows.
#include <BSShaderPPLightingProperty.h>

// PC 00bb4523 constructs the PP lighting base. Only its inherited fields
// are used for pass setup. Do not infer an allocation size for the derived type.
class Lighting30ShaderProperty : public BSShaderPPLightingProperty
{
  public:
    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
};

#ifndef _WIN64
static_assert(offsetof(Lighting30ShaderProperty, ulFlags) == 0x20, "Lighting30 flag bits");
static_assert(offsetof(Lighting30ShaderProperty, fEnvmapScale) == 0x30, "Lighting30 environment scale");
static_assert(offsetof(Lighting30ShaderProperty, spTextures) == 0xac, "Lighting30 textures");
static_assert(offsetof(Lighting30ShaderProperty, TextureClampMode) == 0xd8, "Lighting30 clamp mode");
static_assert(offsetof(Lighting30ShaderProperty, spTexEffectData) == 0xdc, "Lighting30 effect");
static_assert(offsetof(Lighting30ShaderProperty, pHairTintColor) == 0x84, "Lighting30 hair tint");
static_assert(offsetof(Lighting30ShaderProperty, fParallaxOccMaxPasses) == 0xe8, "Parallax passes");
static_assert(offsetof(Lighting30ShaderProperty, fParallaxOccScale) == 0xec, "Parallax scale");
static_assert(offsetof(Lighting30ShaderProperty::TextureEffectData, spTexture) == 0x6c, "Z-only texture");
static_assert(offsetof(Lighting30ShaderProperty::TextureEffectData, alphaReference) == 0x70, "Alpha reference");
#endif
