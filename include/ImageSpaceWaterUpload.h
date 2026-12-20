#pragma once
#include <d3d9.h>

// The destination is borrowed from the renderer. Utility textures normally
// lock directly. On D3D9Ex the default pool may require a staging upload.
namespace WaterFFT
{
template<class WriteRow>
bool UploadRows(IDirect3DTexture9& dest, unsigned width, unsigned height,
                unsigned stride, WriteRow write)
{
    if (stride != 2 && stride != 4 && stride != 16)
        return false;
    auto* texture = &dest;
    D3DSURFACE_DESC desc{};
    if (FAILED(texture->GetLevelDesc(0, &desc)) || desc.Width != width || desc.Height != height)
        return false;
    const auto format = stride == 2 ? D3DFMT_L16 : stride == 4 ? D3DFMT_R32F : D3DFMT_A32B32G32R32F;
    if (desc.Format != format)
        return false;

    IDirect3DDevice9* device = nullptr;
    IDirect3DTexture9* staging = nullptr;
    IDirect3DTexture9* target = texture;
    D3DLOCKED_RECT lock{};
    if (FAILED(texture->LockRect(0, &lock, nullptr, 0)))
    {
        if (desc.Pool != D3DPOOL_DEFAULT || FAILED(texture->GetDevice(&device)))
            return false;
        if (FAILED(device->CreateTexture(width, height, 1, 0, format, D3DPOOL_SYSTEMMEM, &staging, nullptr)) ||
            FAILED(staging->LockRect(0, &lock, nullptr, 0)))
        {
            if (staging)
                staging->Release();
            device->Release();
            return false;
        }
        target = staging;
    }
    const unsigned bytes = width * stride;
    const bool valid = lock.pBits && lock.Pitch >= static_cast<int>(bytes);
    if (valid)
        for (unsigned row = 0; row < height; ++row)
            write(row, static_cast<unsigned char*>(lock.pBits) + row * lock.Pitch, bytes);
    HRESULT hr = target->UnlockRect(0);
    if (staging)
    {
        if (valid && SUCCEEDED(hr))
            hr = device->UpdateTexture(staging, texture);
        staging->Release();
        device->Release();
    }
    return valid && SUCCEEDED(hr);
}
}
