#include "../../include/BSProjectedShadows.h"

// PC 011f95e4 / 011f95e8. Tree and grid cleanup release these independently
// of the default shader textures released by ReleaseShaderTextures.
namespace BSProjectedShadows
{
NiPointer<NiTexture> projectedShadow;
NiPointer<NiTexture> projectedShadowMask;
}

NiTexture* BSShaderManager_GetProjectedShadowTexture()
{
    return BSProjectedShadows::projectedShadow.m_pObject;
}

// @fnv 0x00664820
void BSShaderManager_SetProjectedShadowTexture(NiTexture* texture)
{
    BSProjectedShadows::projectedShadow = texture;
}

NiTexture* BSShaderManager_GetProjectedShadowMaskTexture()
{
    return BSProjectedShadows::projectedShadowMask.m_pObject;
}

// @fnv 0x00451570
void BSShaderManager_SetProjectedShadowMaskTexture(void* texture)
{
    BSProjectedShadows::projectedShadowMask = static_cast<NiTexture*>(texture);
}
