#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <utility>

#include "fnv_d3d9_device.h"

namespace FnvStartup {
namespace {

// 0x004dcbe0 (engine index -> SDK format).
constexpr D3DFORMAT backBufferFormats[] = {
    D3DFMT_UNKNOWN, D3DFMT_R8G8B8, D3DFMT_A8R8G8B8, D3DFMT_X8R8G8B8,
    D3DFMT_R5G6B5, D3DFMT_X1R5G5B5, D3DFMT_A1R5G5B5, D3DFMT_A4R4G4B4,
    D3DFMT_R3G3B2, D3DFMT_A8, D3DFMT_A8R3G3B2, D3DFMT_X4R4G4B4,
    D3DFMT_R16F, D3DFMT_G16R16F, D3DFMT_A16B16G16R16, D3DFMT_A16B16G16R16F,
    D3DFMT_R32F, D3DFMT_G32R32F, D3DFMT_A32B32G32R32F
};
constexpr UINT intervals[] = {
    D3DPRESENT_INTERVAL_IMMEDIATE, D3DPRESENT_INTERVAL_ONE, D3DPRESENT_INTERVAL_TWO,
    D3DPRESENT_INTERVAL_THREE, D3DPRESENT_INTERVAL_FOUR
};

// 0x00e69510. Modes 4-6 use REF; retail does not fall through from HAL into REF.
constexpr DWORD vertexProcessing[] = {
    D3DCREATE_PUREDEVICE | D3DCREATE_HARDWARE_VERTEXPROCESSING,
    D3DCREATE_HARDWARE_VERTEXPROCESSING,
    D3DCREATE_MIXED_VERTEXPROCESSING,
    D3DCREATE_SOFTWARE_VERTEXPROCESSING,
    D3DCREATE_SOFTWARE_VERTEXPROCESSING,
    D3DCREATE_HARDWARE_VERTEXPROCESSING,
    D3DCREATE_MIXED_VERTEXPROCESSING,
};

template <typename T, size_t N> constexpr size_t Count(const T (&)[N]) { return N; }

bool CloseAspect(UINT w, UINT h, double target)
{
    if (!h)
        return false;
    const double actual = static_cast<double>(w) / h;
    const auto match = [](double a, double b) { return a - b > -0.01 && a - b < 0.01; };
    return match(actual, target) || (match(target, 1.25) && match(actual, 4.0 / 3.0));
}

bool CheckFullScreenMode(IDirect3D9& api, const DeviceRequest& request, D3DFORMAT format, UINT& refresh)
{
    const UINT count = api.GetAdapterModeCount(request.adapter, format);
    UINT best = 0;
    UINT distance = UINT_MAX;
    for (UINT i = 0; i < count; ++i)
    {
        D3DDISPLAYMODE mode{};
        if (FAILED(api.EnumAdapterModes(request.adapter, format, i, &mode)) ||
            mode.Width != request.width || mode.Height != request.height)
            continue;
        const UINT delta = mode.RefreshRate > request.refreshRate ?
            mode.RefreshRate - request.refreshRate : request.refreshRate - mode.RefreshRate;
        if (!best || delta < distance)
        {
            best = mode.RefreshRate;
            distance = delta;
        }
    }
    refresh = best;
    return best != 0;
}

// Port the presentation choices of 0x00e6bf50 using capability queries, rather
// than using the old descriptor tables and hard-coded offsets into a renderer.
HRESULT BuildPresentation(IDirect3D9& api, const DeviceRequest& request, D3DDEVTYPE type,
                          const D3DCAPS9& caps, D3DPRESENT_PARAMETERS& present, D3DFORMAT& adapterFormat)
{
    D3DDISPLAYMODE desktop{};
    HRESULT hr = api.GetAdapterDisplayMode(request.adapter, &desktop);
    if (FAILED(hr))
        return hr;

    present = {};
    present.BackBufferWidth = request.width;
    present.BackBufferHeight = request.height;
    present.hDeviceWindow = request.deviceWindow;
    present.Windowed = !(request.flags & 4);
    present.EnableAutoDepthStencil = !(request.flags & 1);
    const bool use16BitColor = (request.flags & 16) != 0;
    const D3DFORMAT automaticFormats[] = {
        use16BitColor ? D3DFMT_R5G6B5 : D3DFMT_X8R8G8B8,
        use16BitColor ? D3DFMT_X1R5G5B5 : D3DFMT_A8R8G8B8
    };
    adapterFormat = desktop.Format;
    const auto choose = [&](D3DFORMAT candidate) {
        if (candidate == D3DFMT_UNKNOWN)
            return false;
        const D3DFORMAT displayFormat = present.Windowed ? desktop.Format : candidate;
        UINT refresh = 0;
        if (FAILED(api.CheckDeviceType(request.adapter, type, displayFormat, candidate, present.Windowed)) ||
            (!present.Windowed && !CheckFullScreenMode(api, request, candidate, refresh)))
            return false;
        present.BackBufferFormat = candidate;
        present.FullScreen_RefreshRateInHz = present.Windowed ? 0 : refresh;
        adapterFormat = displayFormat;
        return true;
    };
    if (request.backBufferFormat)
    {
        if (request.backBufferFormat >= Count(backBufferFormats) ||
            !choose(backBufferFormats[request.backBufferFormat]))
            return D3DERR_NOTAVAILABLE;
    }
    else if (!choose(automaticFormats[0]) && !choose(automaticFormats[1]))
        return D3DERR_NOTAVAILABLE;

    if (present.EnableAutoDepthStencil)
    {
        const auto supports = [&](D3DFORMAT candidate) {
            return SUCCEEDED(api.CheckDeviceFormat(request.adapter, type, adapterFormat,
                                 D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_SURFACE, candidate)) &&
                   SUCCEEDED(api.CheckDepthStencilMatch(request.adapter, type, adapterFormat,
                                 present.BackBufferFormat, candidate));
        };
        if (request.depthFormat != D3DFMT_UNKNOWN)
        {
            if (!supports(request.depthFormat))
                return D3DERR_NOTAVAILABLE;
            present.AutoDepthStencilFormat = request.depthFormat;
        }
        else
        {
            constexpr D3DFORMAT depthOnly[] = {D3DFMT_D32, D3DFMT_D24X8, D3DFMT_D16};
            constexpr D3DFORMAT depthAndStencil[] = {D3DFMT_D24S8, D3DFMT_D24X4S4, D3DFMT_D15S1};
            const auto& choices = (request.flags & 8) ? depthAndStencil : depthOnly;
            if (!(request.flags & 8) && use16BitColor && supports(D3DFMT_D16))
                present.AutoDepthStencilFormat = D3DFMT_D16;
            else
                for (D3DFORMAT format : choices)
                    if (supports(format))
                    {
                        present.AutoDepthStencilFormat = format;
                        break;
                    }
            if (present.AutoDepthStencilFormat == D3DFMT_UNKNOWN)
                return D3DERR_NOTAVAILABLE;
        }
    }

    const unsigned mode = request.frameBufferMode;
    present.Flags = mode == 1 ? D3DPRESENTFLAG_LOCKABLE_BACKBUFFER : 0;
    present.SwapEffect = D3DSWAPEFFECT_DISCARD;
    if (mode <= 1 && request.swapEffect >= 2 && request.swapEffect <= 3)
        present.SwapEffect = static_cast<D3DSWAPEFFECT>(request.swapEffect);
    present.BackBufferCount = request.backBufferCount < 1 ? 1 : request.backBufferCount > 3 ? 3 : request.backBufferCount;
    if (present.SwapEffect == D3DSWAPEFFECT_COPY)
        present.BackBufferCount = 1;

    // 0x00b6c200: high bit selects nonmaskable and the remaining bits
    // encode the quality level. Otherwise the value is the sample count.
    const bool nonmaskable = (mode & 0x80000000) != 0;
    const auto samples = nonmaskable ? D3DMULTISAMPLE_NONMASKABLE :
        mode >= 2 && mode <= 16 ? static_cast<D3DMULTISAMPLE_TYPE>(mode) : D3DMULTISAMPLE_NONE;
    DWORD colorLevels = 0;
    DWORD depthLevels = 0;
    if (samples != D3DMULTISAMPLE_NONE &&
        SUCCEEDED(api.CheckDeviceMultiSampleType(request.adapter, type, present.BackBufferFormat,
                                                present.Windowed, samples, &colorLevels)) &&
        (!present.EnableAutoDepthStencil ||
         SUCCEEDED(api.CheckDeviceMultiSampleType(request.adapter, type, present.AutoDepthStencilFormat,
                                                 present.Windowed, samples, &depthLevels))))
    {
        DWORD levels = present.EnableAutoDepthStencil && depthLevels < colorLevels ? depthLevels : colorLevels;
        if (levels)
        {
            present.MultiSampleType = samples;
            DWORD quality = nonmaskable ? (mode & 0x7fffffff) : 0;
            present.MultiSampleQuality = quality < levels ? quality : levels - 1;
        }
    }

    // 0x00e69e50 and 0x00e6bf50.
    present.PresentationInterval = request.interval < Count(intervals) ? intervals[request.interval] : D3DPRESENT_INTERVAL_DEFAULT;
    if (present.Windowed)
    {
        if (present.PresentationInterval != D3DPRESENT_INTERVAL_DEFAULT &&
            present.PresentationInterval != D3DPRESENT_INTERVAL_IMMEDIATE &&
            present.PresentationInterval != D3DPRESENT_INTERVAL_ONE)
            present.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    }
    else if (!(caps.PresentationIntervals & present.PresentationInterval))
        present.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
    return S_OK;
}

}

NativeRenderDevice::~NativeRenderDevice()
{
    if (device)
        device->Release();
    if (api)
        api->Release();
}

ImplicitRenderTargets::~ImplicitRenderTargets() { Release(); }

ImplicitRenderTargets::ImplicitRenderTargets(ImplicitRenderTargets&& source) noexcept
    : color(std::exchange(source.color, nullptr)), depth(std::exchange(source.depth, nullptr)),
      colorDesc(source.colorDesc), depthDesc(source.depthDesc)
{
    source.colorDesc = {};
    source.depthDesc = {};
}

ImplicitRenderTargets& ImplicitRenderTargets::operator=(ImplicitRenderTargets&& source) noexcept
{
    if (this != &source)
    {
        Release();
        color = std::exchange(source.color, nullptr);
        depth = std::exchange(source.depth, nullptr);
        colorDesc = source.colorDesc;
        depthDesc = source.depthDesc;
        source.colorDesc = {};
        source.depthDesc = {};
    }
    return *this;
}

void ImplicitRenderTargets::Release() noexcept
{
    if (depth)
        std::exchange(depth, nullptr)->Release();
    if (color)
        std::exchange(color, nullptr)->Release();
    depthDesc = {};
    colorDesc = {};
}

HRESULT ImplicitRenderTargets::Acquire(const NativeRenderDevice& native) noexcept
{
    if (!native.device || color || depth)
        return D3DERR_INVALIDCALL;
    ImplicitRenderTargets received;
    // Original implicit buffer creators 0x00e7d6b0 and 0x00e7d850.
    HRESULT status = native.device->GetRenderTarget(0, &received.color);
    if (SUCCEEDED(status))
        status = received.color->GetDesc(&received.colorDesc);
    if (SUCCEEDED(status) && native.presentation.EnableAutoDepthStencil)
    {
        status = native.device->GetDepthStencilSurface(&received.depth);
        if (SUCCEEDED(status))
            status = received.depth->GetDesc(&received.depthDesc);
    }
    if (SUCCEEDED(status))
        *this = std::move(received);
    return status;
}

HRESULT ReadAdapterIdentity(UINT adapter, D3DADAPTER_IDENTIFIER9& identity) noexcept
{
    NativeRenderDevice native;
    native.api = ::Direct3DCreate9(D3D_SDK_VERSION);
    if (!native.api || adapter >= native.api->GetAdapterCount())
        return D3DERR_NOTAVAILABLE;
    return native.api->GetAdapterIdentifier(adapter, 0, &identity);
}

HRESULT ValidateDisplay(DeviceRequest& request, const DisplayRequirements& requirements, bool& resized) noexcept
{
    resized = false;
    if (!request.width || !request.height || request.deviceMode >= Count(vertexProcessing) ||
        request.backBufferFormat >= Count(backBufferFormats))
        return E_INVALIDARG;
    NativeRenderDevice native;
    native.api = ::Direct3DCreate9(D3D_SDK_VERSION);
    if (!native.api || request.adapter >= native.api->GetAdapterCount())
        return D3DERR_NOTAVAILABLE;

    const auto type = request.deviceMode < 4 ? D3DDEVTYPE_HAL : D3DDEVTYPE_REF;
    D3DDISPLAYMODE current{};
    HRESULT status = native.api->GetAdapterDisplayMode(request.adapter, &current);
    if (FAILED(status))
        return status;
    const bool windowed = !(request.flags & 4);
    const auto format = request.backBufferFormat ? backBufferFormats[request.backBufferFormat] : current.Format;
    status = native.api->CheckDeviceType(request.adapter, type, windowed ? current.Format : format, format, windowed);
    if (FAILED(status))
        return status;
    if (requirements.requireShaders)
    {
        status = native.api->GetDeviceCaps(request.adapter, type, &native.caps);
        if (FAILED(status))
            return status;
        if (!(native.caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT) ||
            (native.caps.PixelShaderVersion & 0xffff) < requirements.minPixelShader ||
            (native.caps.VertexShaderVersion & 0xffff) < requirements.minVertexShader)
            return D3DERR_NOTAVAILABLE;
    }
    if (windowed || requirements.ignoreResolutionCheck)
        return S_OK;

    const UINT count = native.api->GetAdapterModeCount(request.adapter, format);
    UINT exact = 0;
    UINT preferred = 0;
    UINT larger = 0;
    UINT desktopWidth = static_cast<UINT>(::GetSystemMetrics(SM_CXSCREEN));
    UINT desktopHeight = static_cast<UINT>(::GetSystemMetrics(SM_CYSCREEN));
    if (!desktopHeight)
    {
        desktopWidth = current.Width;
        desktopHeight = current.Height;
    }
    const double aspect = desktopHeight ? static_cast<double>(desktopWidth) / desktopHeight : 0.0;
    for (UINT i = count; i > 0; --i)
    {
        D3DDISPLAYMODE mode{};
        if (FAILED(native.api->EnumAdapterModes(request.adapter, format, i - 1, &mode)) ||
            mode.Width != request.width || mode.Height < request.height || mode.RefreshRate < 32)
            continue;
        if (mode.Height == request.height)
            exact = mode.Height;
        else if (CloseAspect(mode.Width, mode.Height, aspect) && aspect > 1.26 && mode.Height > preferred)
            preferred = mode.Height;
        else if (!larger)
            larger = mode.Height;
    }
    const UINT selected = exact ? exact : preferred ? preferred : larger;
    if (!selected)
        return D3DERR_NOTAVAILABLE;
    resized = selected != request.height;
    request.height = selected;
    return S_OK;
}

HRESULT CreateD3D9Device(const DeviceRequest& request, NativeRenderDevice& result) noexcept
{
    if (result.api || result.device || !request.width || !request.height ||
        !::IsWindow(request.deviceWindow) || !::IsWindow(request.focusWindow) ||
        request.deviceMode >= Count(vertexProcessing))
        return E_INVALIDARG;

    IDirect3D9Ex* extended = nullptr;
    if (request.useEx)
    {
        HRESULT hr = ::Direct3DCreate9Ex(D3D_SDK_VERSION, &extended);
        if (FAILED(hr))
            return hr;
        result.api = extended;
        result.isEx = true;
    }
    else
        result.api = ::Direct3DCreate9(D3D_SDK_VERSION);
    if (!result.api || request.adapter >= result.api->GetAdapterCount())
        return D3DERR_NOTAVAILABLE;

    HRESULT hr = result.api->GetAdapterIdentifier(request.adapter, 0, &result.adapterIdentity);
    if (FAILED(hr))
        return hr;
    const unsigned lastMode = request.deviceMode < 4 ? 3 : request.deviceMode == 4 ? 4 : 6;
    for (unsigned mode = request.deviceMode; mode <= lastMode; ++mode)
    {
        const auto type = mode < 4 ? D3DDEVTYPE_HAL : D3DDEVTYPE_REF;
        DWORD behavior = vertexProcessing[mode];
        if (request.flags & 0x40)
            behavior |= D3DCREATE_FPU_PRESERVE;
        if (request.flags & 0x20)
            behavior |= D3DCREATE_MULTITHREADED;
        if (FAILED(hr = result.api->GetDeviceCaps(request.adapter, type, &result.caps)) ||
            FAILED(hr = BuildPresentation(*result.api, request, type, result.caps, result.presentation, result.adapterFormat)))
            continue;

        auto& present = result.presentation;
        const auto create = [&]() -> HRESULT {
            if (!extended)
                return result.api->CreateDevice(request.adapter, type, request.focusWindow, behavior, &present, &result.device);
            D3DDISPLAYMODEEX display{sizeof(D3DDISPLAYMODEEX), present.BackBufferWidth,
                present.BackBufferHeight, present.FullScreen_RefreshRateInHz, present.BackBufferFormat,
                D3DSCANLINEORDERING_PROGRESSIVE};
            IDirect3DDevice9Ex* device = nullptr;
            HRESULT status = extended->CreateDeviceEx(request.adapter, type, request.focusWindow, behavior,
                                                      &present, present.Windowed ? nullptr : &display, &device);
            result.device = device;
            return status;
        };
        const UINT requestedCount = present.BackBufferCount;
        hr = create();
        if (FAILED(hr) && requestedCount != present.BackBufferCount)
            hr = create(); // D3D may report a supported count after rejecting the first one.
        if (SUCCEEDED(hr))
        {
            result.behavior = behavior;
            result.deviceMode = mode;
            hr = result.device->GetDeviceCaps(&result.caps);
            if (SUCCEEDED(hr) && (result.caps.MaxTextureBlendStages < 2 || result.caps.MaxSimultaneousTextures < 2))
                hr = D3DERR_NOTAVAILABLE;
            return hr;
        }
    }
    return hr;
}

HRESULT CheckDeviceFormat(const NativeRenderDevice& device, DWORD usage, D3DRESOURCETYPE type, D3DFORMAT format) noexcept
{
    return device.api && device.device ? device.api->CheckDeviceFormat(device.caps.AdapterOrdinal,
        device.caps.DeviceType, device.adapterFormat, usage, type, format) : D3DERR_INVALIDCALL;
}

}
