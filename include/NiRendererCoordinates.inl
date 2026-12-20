#pragma once

#include "NiRenderer.h"
#include "NiRenderTargetGroup.h"

// @fnv 0x00a6fa30
bool NiRenderer::MapScreenCoordinates(unsigned int x, unsigned int y, float& outX, float& outY,
                                      const NiRenderTargetGroup* group)
{
    if (!group)
        group = GetDefaultRT();
    const unsigned int width = group->GetWidth(0);
    const unsigned int height = group->GetHeight(0);
    if (!width || !height)
        return false;

    outX = static_cast<float>(x) / static_cast<float>(width);
    outY = 1.0f - static_cast<float>(y) / static_cast<float>(height);
    return true;
}
