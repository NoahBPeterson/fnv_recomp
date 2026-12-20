#pragma once

#include "../../include/BSShaderProperty.h"
#include "../../include/BSRenderedTexture.h"
#include "../../include/ShadowSceneLight.h"

extern BSShaderProperty::ShaderPassEntry* DAT_011f91e0;
extern unsigned int DAT_011f91e4;

namespace BSBatchPass
{
#ifndef _WIN64
constexpr size_t shadowLightsOffset = offsetof(BSShaderProperty::ShaderPassEntry, m_ppShadowSceneLights);
constexpr size_t shadowTargetOffset = offsetof(ShadowSceneLight, spDynamicShadowMap);
constexpr size_t shadowSlotsOffset = offsetof(BSRenderedTexture, spTexture);
static_assert(shadowLightsOffset == 0x0c, "Shader pass shadow lights");
static_assert(shadowTargetOffset == 0x10c, "Dynamic shadow target");
static_assert(shadowSlotsOffset == 0x30, "Rendered texture slots");
#endif

// The source declaration stores raw pointers; native render targets use NiPointer.
inline NiRenderedTexture* BorrowShadowTexture(NiRenderedTexture* texture)
{
    return texture;
}
inline NiRenderedTexture* BorrowShadowTexture(const NiPointer<NiRenderedTexture>& texture)
{
    return texture.m_pObject;
}

// PC 00bac9a3 and 00bd499c both call 004bc320 with slot zero. It accepts a
// null rendered target and returns a borrowed texture, not a new reference.
inline NiRenderedTexture* FirstLightShadowTexture()
{
    const ShadowSceneLight* light = DAT_011f91e0->m_ppShadowSceneLights[0];
    const BSRenderedTexture* target = light->spDynamicShadowMap.m_pObject;
    return target ? BorrowShadowTexture(target->spTexture[0]) : nullptr;
}
}
