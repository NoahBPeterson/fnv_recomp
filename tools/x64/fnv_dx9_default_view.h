#pragma once

#include "NiFrustum.h"
#include <d3d9.h>

namespace FnvStartup {

struct DX9DefaultView {
    D3DMATRIX view{};
    D3DMATRIX projection{};
    D3DMATRIX viewProjection{};
    D3DMATRIX inverseView{};
    NiFrustum frustum{};
    D3DVIEWPORT9 viewport{};
};

inline D3DMATRIX MultiplyDX9Matrices(const D3DMATRIX& a, const D3DMATRIX& b)
{
    D3DMATRIX result{};
    for (unsigned row = 0; row < 4; ++row)
        for (unsigned column = 0; column < 4; ++column)
            for (unsigned k = 0; k < 4; ++k)
                result.m[row][column] += a.m[row][k] * b.m[k][column];
    return result;
}

// PC 0x00e735ba..0x00e73632, normal startup branch of SetupCamera (0x00e6c780).
// At startup the origin is zero; direction=X, up=Y, right=Z. No user clip plane.
inline bool InitializeDX9DefaultView(IDirect3DDevice9& device, unsigned width, unsigned height, DX9DefaultView& out)
{
    if (!width || !height)
        return false;
    DX9DefaultView next{};
    next.view._13 = next.view._22 = next.view._31 = next.view._44 = 1.0f;
    next.inverseView = next.view; // reverse the orthonormal game-to-D3D basis at the zero origin

    auto& frustum = next.frustum;
    frustum.left = frustum.bottom = -1.0f;
    frustum.right = frustum.top = 1.0f;
    frustum.nearPlane = 0.1f;
    frustum.farPlane = 1.0f;
    frustum.ortho = false;
    auto& projection = next.projection;
    const float reciprocalDepth = 1.0f / (frustum.farPlane - frustum.nearPlane);
    projection._11 = 2.0f / (frustum.right - frustum.left);
    projection._22 = 2.0f / (frustum.top - frustum.bottom);
    projection._33 = frustum.farPlane * reciprocalDepth;
    projection._34 = 1.0f;
    projection._43 = -frustum.farPlane * frustum.nearPlane * reciprocalDepth;
    next.viewProjection = MultiplyDX9Matrices(next.view, projection);
    next.viewport = {0, 0, width, height, 0.0f, 1.0f};

    if (FAILED(device.SetTransform(D3DTS_VIEW, &next.view)) ||
        FAILED(device.SetTransform(D3DTS_PROJECTION, &next.projection)) ||
        FAILED(device.SetViewport(&next.viewport)))
        return false;
    out = next;
    return true;
}
}
