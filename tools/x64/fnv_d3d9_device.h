#pragma once

#include <d3d9.h>

namespace FnvStartup {

struct DeviceRequest {
    UINT width;
    UINT height;
    unsigned flags;
    HWND deviceWindow;
    HWND focusWindow;
    UINT adapter;
    unsigned deviceMode;
    unsigned backBufferFormat; // Gamebryo index (0 = automatic).
    D3DFORMAT depthFormat;
    unsigned interval;         // Gamebryo index, not a D3DPRESENT_INTERVAL bitmask.
    unsigned swapEffect;
    unsigned frameBufferMode;
    UINT backBufferCount;
    UINT refreshRate;
    bool useEx;
};

struct DisplayRequirements {
    bool requireShaders;
    bool ignoreResolutionCheck;
    unsigned minPixelShader;
    unsigned minVertexShader;
};

// 0x004dc710: validate the requested adapter/mode and, in fullscreen,
// choose a compatible height at the same width when needed.
HRESULT ValidateDisplay(DeviceRequest&, const DisplayRequirements&, bool& resized) noexcept;
HRESULT ReadAdapterIdentity(UINT adapter, D3DADAPTER_IDENTIFIER9&) noexcept;

// Owns both COM references until renderer initialization takes its own.
struct NativeRenderDevice {
    IDirect3D9* api = nullptr;
    IDirect3DDevice9* device = nullptr;
    D3DPRESENT_PARAMETERS presentation{};
    D3DCAPS9 caps{};
    D3DADAPTER_IDENTIFIER9 adapterIdentity{};
    D3DFORMAT adapterFormat = D3DFMT_UNKNOWN;
    DWORD behavior = 0;
    unsigned deviceMode = 0;
    bool isEx = false;

    NativeRenderDevice() = default;
    ~NativeRenderDevice();
    NativeRenderDevice(const NativeRenderDevice&) = delete;
    NativeRenderDevice& operator=(const NativeRenderDevice&) = delete;
};

// The implicit target surfaces are device-owned; the renderer owns the
// references returned by GetRenderTarget/GetDepthStencilSurface until reset.
class ImplicitRenderTargets {
public:
    ImplicitRenderTargets() = default;
    ~ImplicitRenderTargets();
    ImplicitRenderTargets(ImplicitRenderTargets&&) noexcept;
    ImplicitRenderTargets& operator=(ImplicitRenderTargets&&) noexcept;
    ImplicitRenderTargets(const ImplicitRenderTargets&) = delete;
    ImplicitRenderTargets& operator=(const ImplicitRenderTargets&) = delete;

    HRESULT Acquire(const NativeRenderDevice&) noexcept;
    void Release() noexcept;
    IDirect3DSurface9* Color() const noexcept { return color; }
    IDirect3DSurface9* Depth() const noexcept { return depth; }
    const D3DSURFACE_DESC& ColorDescription() const noexcept { return colorDesc; }
    const D3DSURFACE_DESC& DepthDescription() const noexcept { return depthDesc; }

private:
    IDirect3DSurface9* color = nullptr;
    IDirect3DSurface9* depth = nullptr;
    D3DSURFACE_DESC colorDesc{};
    D3DSURFACE_DESC depthDesc{};
};

// Device and capabilities phase of 0x00e76210 -> 0x00e72e60. Call with a
// fresh result; on failure its COM references are released by the destructor.
HRESULT CreateD3D9Device(const DeviceRequest&, NativeRenderDevice&) noexcept;
HRESULT CheckDeviceFormat(const NativeRenderDevice&, DWORD usage, D3DRESOURCETYPE, D3DFORMAT) noexcept;

}
