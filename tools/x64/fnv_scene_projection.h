#pragma once

#include "NiFrustum.h"
#include <cmath>

namespace FnvStartup {

// 0x00c52020 (BSSceneGraph::SetCameraFOV). A menu graph using its own
// camera bypasses the world-camera 4:3 adjustment. Overrides use it.
inline bool BuildSceneFrustum(NiFrustum& view, float fov, float nearPlane, float farPlane,
                              float width, float height, bool unscaledMenuCamera)
{
    if (!(fov > 0.0f && fov < 180.0f && nearPlane > 0.0f && farPlane > nearPlane &&
          width > 0.0f && height > 0.0f && std::isfinite(farPlane) &&
          std::isfinite(width) && std::isfinite(height)))
        return false;
    const float heightOverWidth = height / width;
    if (!(heightOverWidth > 0.0f && std::isfinite(heightOverWidth)))
        return false;
    const double halfRadians = fov * 0.01745329238474369 * 0.5;
    const float halfTangent = static_cast<float>(std::tan(halfRadians));
    const float scale = unscaledMenuCamera ? 1.0f : 0.75f / heightOverWidth;
    NiFrustum next{};
    next.left = -halfTangent * scale;
    next.right = halfTangent * scale;
    next.top = halfTangent * heightOverWidth * scale;
    next.bottom = -next.top;
    next.nearPlane = nearPlane;
    next.farPlane = farPlane;
    next.ortho = false;
    if (!std::isfinite(next.right) || !std::isfinite(next.top))
        return false;
    view = next;
    return true;
}

}
