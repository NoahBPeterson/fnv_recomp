#pragma once

#include "NiPixelData.h"
#include <d3d9.h>
#include <cstddef>
#include <cstring>
#include <memory>

namespace FnvStartup {

struct ReleaseTexture {
    void operator()(IDirect3DTexture9* texture) const { texture->Release(); }
};
using DX9Texture = std::unique_ptr<IDirect3DTexture9, ReleaseTexture>;

inline DX9Texture NewDX9Texture(IDirect3DDevice9& device, const NiPixelData& pixels, D3DPOOL pool)
{
    IDirect3DTexture9* raw = nullptr;
    if (FAILED(device.CreateTexture(pixels.GetWidth(), pixels.GetHeight(), pixels.m_uiMipmapLevels, 0,
            static_cast<D3DFORMAT>(pixels.m_kPixelFormat.m_uiRendererHint), pool, &raw, nullptr)))
        return {};
    return DX9Texture(raw);
}

// CPU pixels already match the selected D3DFORMAT. Pixel conversion,
// disk-backed DDS loading and cubemaps follow their own paths.
inline bool WriteDX9Levels(IDirect3DTexture9& stage, const NiPixelData& pixels)
{
    if (!pixels.m_pucPixels || !pixels.m_uiMipmapLevels || pixels.m_uiFaces != 1 ||
        stage.GetLevelCount() != pixels.m_uiMipmapLevels)
        return false;
    for (unsigned level = 0; level < pixels.m_uiMipmapLevels; ++level)
    {
        const unsigned width = pixels.GetWidth(level);
        const unsigned height = pixels.GetHeight(level);
        D3DSURFACE_DESC desc{};
        if (FAILED(stage.GetLevelDesc(level, &desc)) || desc.Width != width || desc.Height != height ||
            desc.Format != static_cast<D3DFORMAT>(pixels.m_kPixelFormat.m_uiRendererHint))
            return false;
        const bool compressed = pixels.m_kPixelFormat.IsCompressed();
        const size_t rows = compressed ? (static_cast<size_t>(height) + 3) / 4 : height;
        const size_t rowBytes = compressed ? (static_cast<size_t>(width) + 3) / 4 *
            (pixels.m_kPixelFormat.m_eFormat == NiPixelFormat::FORMAT_DXT1 ? 8 : 16)
            : static_cast<size_t>(width) * pixels.m_uiPixelStride;
        if (!rows || !rowBytes || rowBytes > pixels.GetSizeInBytes(level) / rows)
            return false;
        D3DLOCKED_RECT lock{};
        if (FAILED(stage.LockRect(level, &lock, nullptr, 0)))
            return false;
        const bool valid = lock.pBits && lock.Pitch > 0 && static_cast<size_t>(lock.Pitch) >= rowBytes;
        if (valid)
        {
            auto* dst = static_cast<unsigned char*>(lock.pBits);
            const auto* src = pixels.GetPixels(level, 0);
            for (size_t row = 0; row < rows; ++row)
                std::memcpy(dst + row * lock.Pitch, src + row * rowBytes, rowBytes);
        }
        if (FAILED(stage.UnlockRect(level)) || !valid)
            return false;
    }
    return true;
}

inline DX9Texture UploadDX9Texture(IDirect3DDevice9& device, bool useEx, const NiPixelData& pixels)
{
    if (pixels.m_uiFaces != 1 || !pixels.m_uiMipmapLevels || !pixels.m_pucPixels ||
        !pixels.GetWidth() || !pixels.GetHeight() ||
        pixels.m_kPixelFormat.m_uiRendererHint == D3DFMT_UNKNOWN || pixels.m_kPixelFormat.m_uiRendererHint == 0xffffffffu)
        return {};
    auto stage = NewDX9Texture(device, pixels, useEx ? D3DPOOL_SYSTEMMEM : D3DPOOL_MANAGED);
    if (!stage || !WriteDX9Levels(*stage, pixels))
        return {};
    if (!useEx)
        return stage;
    auto gpu = NewDX9Texture(device, pixels, D3DPOOL_DEFAULT);
    return gpu && SUCCEEDED(device.UpdateTexture(stage.get(), gpu.get())) ? std::move(gpu) : DX9Texture{};
}

}
