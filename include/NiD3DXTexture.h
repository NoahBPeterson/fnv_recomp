#pragma once

struct IDirect3DDevice9;
// The texture loader uses the SDK COM interfaces in this namespace. Keep
// each output typed until the loader takes its base-texture reference.
namespace directx9
{
    struct IDirect3DTexture9;
    struct IDirect3DCubeTexture9;
    struct IDirect3DVolumeTexture9;
}

namespace NiD3DX
{
    struct ImageInfo
    {
        unsigned Width, Height, Depth, MipLevels;
        int Format, ResourceType, ImageFileFormat;
    };
    long __stdcall GetImageInfoFromFileInMemory(const void* bytes, unsigned size, ImageInfo* info);
    long __stdcall CreateTextureFromFileInMemory(IDirect3DDevice9* device, const void* bytes,
        unsigned size, directx9::IDirect3DTexture9** texture);
    long __stdcall CreateCubeTextureFromFileInMemory(IDirect3DDevice9* device, const void* bytes,
        unsigned size, directx9::IDirect3DCubeTexture9** texture);
    long __stdcall CreateVolumeTextureFromFileInMemory(IDirect3DDevice9* device, const void* bytes,
        unsigned size, directx9::IDirect3DVolumeTexture9** texture);
}
