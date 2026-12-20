// Win32 D3DX9_38: create three in-memory resources on a hidden native device.
// Do not use the game window, installed assets, or the render loop.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "fnv_d3d9_device.h"
#include "NiD3DXTexture.h"
#include <cassert>
#include <cstdio>

static void VerifyTextures(IDirect3DDevice9* device)
{
    // 4x4 A8R8G8B8: identical face/volume layout up to the payload size.
    constexpr unsigned side = 4, area = side * side, header = 32;
    DWORD dds[header + area * 6]{};
    dds[0] = 0x20534444;
    dds[1] = 124;
    dds[2] = 0x100f;
    dds[3] = dds[4] = side;
    dds[5] = side * sizeof(DWORD);
    dds[19] = 32;
    dds[20] = 0x41;
    dds[22] = 32;
    dds[23] = 0xff0000;
    dds[24] = 0x00ff00;
    dds[25] = 0x0000ff;
    dds[26] = 0xff000000;
    dds[27] = 0x1000;
    for (unsigned face = 0; face < 6; ++face)
        for (unsigned n = 0; n < area; ++n)
            dds[header + area * face + n] = 0xff3265a0u + face;
    const unsigned flatSize = (header + area) * sizeof(DWORD);
    NiD3DX::ImageInfo info{};
    assert(NiD3DX::GetImageInfoFromFileInMemory(dds, flatSize, &info) == S_OK);
    assert(info.ResourceType == D3DRTYPE_TEXTURE && info.Format == D3DFMT_A8R8G8B8);
    directx9::IDirect3DTexture9* tex = nullptr;
    assert(SUCCEEDED(NiD3DX::CreateTextureFromFileInMemory(device, dds, flatSize, &tex)) && tex);
    // This TU uses the global SDK interfaces; the port imports them in directx9.
    auto flat = reinterpret_cast<IDirect3DTexture9*>(tex);
    D3DLOCKED_RECT rect{};
    assert(flat->GetType() == D3DRTYPE_TEXTURE);
    assert(SUCCEEDED(flat->LockRect(0, &rect, nullptr, D3DLOCK_READONLY)));
    assert(*static_cast<const DWORD*>(rect.pBits) == dds[header]);
    assert(SUCCEEDED(flat->UnlockRect(0)));
    flat->Release();

    dds[27] |= 8;
    dds[28] = 0xfe00;
    assert(NiD3DX::GetImageInfoFromFileInMemory(dds, sizeof(dds), &info) == S_OK);
    assert(info.ResourceType == D3DRTYPE_CUBETEXTURE);
    directx9::IDirect3DCubeTexture9* cubeOut = nullptr;
    assert(SUCCEEDED(NiD3DX::CreateCubeTextureFromFileInMemory(device, dds, sizeof(dds), &cubeOut)) && cubeOut);
    auto cube = reinterpret_cast<IDirect3DCubeTexture9*>(cubeOut);
    assert(cube->GetType() == D3DRTYPE_CUBETEXTURE);
    for (unsigned i = 0; i != 6; ++i)
    {
        auto face = static_cast<D3DCUBEMAP_FACES>(i);
        assert(SUCCEEDED(cube->LockRect(face, 0, &rect, nullptr, D3DLOCK_READONLY)));
        assert(*static_cast<const DWORD*>(rect.pBits) == dds[header + i * area]);
        assert(SUCCEEDED(cube->UnlockRect(face, 0)));
    }
    cube->Release();

    dds[2] |= 0x800000;
    dds[6] = 2;
    dds[28] = 0x200000;
    const unsigned volumeSize = (header + 2 * area) * sizeof(DWORD);
    assert(NiD3DX::GetImageInfoFromFileInMemory(dds, volumeSize, &info) == S_OK);
    assert(info.ResourceType == D3DRTYPE_VOLUMETEXTURE && info.Depth == 2);
    directx9::IDirect3DVolumeTexture9* volumeOut = nullptr;
    assert(SUCCEEDED(NiD3DX::CreateVolumeTextureFromFileInMemory(device, dds, volumeSize, &volumeOut)) && volumeOut);
    auto volume = reinterpret_cast<IDirect3DVolumeTexture9*>(volumeOut);
    assert(volume->GetType() == D3DRTYPE_VOLUMETEXTURE);
    D3DLOCKED_BOX box{};
    assert(SUCCEEDED(volume->LockBox(0, &box, nullptr, D3DLOCK_READONLY)));
    for (unsigned z = 0; z != 2; ++z)
    {
        const auto face = static_cast<const unsigned char*>(box.pBits) + z * box.SlicePitch;
        assert(*reinterpret_cast<const DWORD*>(face) == dds[header + z * area]);
    }
    assert(SUCCEEDED(volume->UnlockBox(0)));
    volume->Release();
}

int main()
{
    HWND window = CreateWindowExW(0, L"STATIC", L"Win32 texture test", WS_OVERLAPPEDWINDOW,
                                  0, 0, 128, 128, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    assert(window);
    {
        FnvStartup::DeviceRequest request{64, 64, 8, window, window, D3DADAPTER_DEFAULT,
            0, 3, D3DFMT_UNKNOWN, 3, 0, 0, 0, 60, false};
        FnvStartup::NativeRenderDevice native;
        assert(SUCCEEDED(FnvStartup::CreateD3D9Device(request, native)) && native.device);
        VerifyTextures(native.device);
    }
    DestroyWindow(window);
    std::puts("Win32 real D3D9 device: D3DX 2D, six cube faces and two volume slices read back correctly.");
}
