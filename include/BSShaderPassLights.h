#pragma once

#include "BSShaderLightingProperty.h"
#include "NiLight.h"
#include "ShadowSceneLight.h"

// PC 00bb4f45 and 00c060ad use the same refresh policy for cached passes.
// The caller owns the cache key and dirty bit. False invalidates the key.
inline bool RefreshCachedPassLights(BSShaderLightingProperty& lighting,
                                    BSShaderProperty::ShaderPassList& list, ShadowSceneLight* sun)
{
    for (unsigned int i = 0; i < list.m_uiCount; ++i)
    {
        auto& pass = *list.m_kRenderPasses.m_pBase[i];
        const auto type = pass.m_usShaderPassType;
        void* cursor = nullptr;
        if (type >= 0x17f && type <= 0x1ba)
        {
            // PC counts in BL, including the sunlight slot. The count query
            // is not interchangeable: iteration stops at a null payload.
            unsigned char count = 1;
            for (auto* light = lighting.GetFirstActiveNonShadowLight(cursor); light;
                 light = lighting.GetNextActiveNonShadowLight(cursor))
                ++count;
            if (!count)
            {
                pass.m_ucLightCount = 0;
                continue;
            }
            if (pass.m_ucLightCapacity < count)
            {
                pass.FreeLightArray();
                pass.AllocateLightArray(count);
                pass.m_ucLightCapacity = count;
            }
            auto* light = lighting.GetFirstActiveNonShadowLight(cursor);
            pass.m_ppShadowSceneLights[0] = sun;
            unsigned int used = 1;
            while (light && used < count)
            {
                pass.m_ppShadowSceneLights[used++] = light;
                light = lighting.GetNextActiveNonShadowLight(cursor);
            }
            pass.m_ucLightCount = static_cast<unsigned char>(used);
        }
        else if (pass.m_ucLightCount == 1 && type >= 0x1bd && type <= 0x1c3)
        {
            auto* light = lighting.GetFirstActiveNonShadowLight(cursor);
            pass.m_ppShadowSceneLights[0] = light ? light : sun;
        }
        else if (pass.m_ucLightCount == 1 && type >= 0x1c4 && type <= 0x1c7)
        {
            auto* light = lighting.GetFirstActiveLight(cursor);
            if (!light || !light->bCastShadow || (light->spLight.m_pObject->m_uFlags & 1))
                return false;
            pass.m_ppShadowSceneLights[0] = light;
        }
    }
    return true;
}
