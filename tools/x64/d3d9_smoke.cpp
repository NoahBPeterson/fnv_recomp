#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "fnv_d3d9_device.h"
#include "fnv_d3d9_query.h"
#include "fnv_render_cleanup.h"
#include "fnv_render_target_pool.h"
#include "fnv_dx9_render_texture.h"
#include "fnv_device_notifications.h"
#include "fnv_dx9_pixel_format.h"
#include <cstdio>
#include <utility>
#include <cstring>
#include "ImageSpaceWaterUpload.h"

namespace {
constexpr COLORREF expectedPixel = 0x003579bd;

struct CallTrace {
    unsigned sequence = 0;
    bool sleep = false;
};
bool RecordReset(bool before, void* context)
{
    auto& trace = *static_cast<CallTrace*>(context);
    trace.sequence = trace.sequence * 10 + (before ? 1u : 2u);
    return !trace.sleep;
}
bool RecordLost(void* context)
{
    ++static_cast<CallTrace*>(context)->sequence;
    return true;
}
bool CheckCallbacks()
{
    FnvStartup::DeviceNotifications<FnvStartup::ResetDeviceCallback> resets;
    FnvStartup::DeviceNotifications<FnvStartup::LostDeviceCallback> losses;
    CallTrace first{}, second{};
    if (resets.Add(RecordReset, &first) != 0 || resets.Add(RecordReset, &second) != 1 ||
        !resets.Remove(RecordReset) || !resets.Notify(true) || !resets.Notify(false) ||
        first.sequence || second.sequence != 12 || !resets.Remove(RecordReset) ||
        resets.Remove(RecordReset) || resets.Add(RecordReset, &first) != 1)
        return false;
    first.sleep = true;
    if (resets.Add(RecordReset, &second) != 2 || resets.Notify(true) ||
        first.sequence != 1 || second.sequence != 12)
        return false;
    return losses.Add(RecordLost, &second) == 0 && losses.Notify() && second.sequence == 13;
}

// Exercise the actual storage policy independently of the device. Check that
// every list transfer preserves one owning reference and never duplicates it.
bool CheckTexturePool()
{
    struct Texture {
        int iAliasedType = -1;
        int references = 0;
        unsigned GetWidth(int) const { return 64; }
        unsigned GetHeight(int) const { return 32; }
    };
    struct Owner {
        Texture* m_pObject;
        explicit Owner(Texture* p) : m_pObject(p) { if (p) ++p->references; }
        Owner(const Owner& o) : Owner(o.m_pObject) {}
        ~Owner() { if (m_pObject) --m_pObject->references; }
    };
    Texture named[5], ordinary, reflection, pinned, unknown;
    FnvStartup::RenderTargetPool<Texture, Owner> pool;
    pool.Return(nullptr);
    int index = 0;
    for (int kind : {43, 17, 9, 22, 19})
    {
        auto* t = &named[index++];
        t->iAliasedType = kind;
        pool.Return(t);
        pool.Return(t);
        if (pool.TakeNamed(kind) != t || pool.TakeNamed(kind) || t->references != 1)
            return false;
        pool.Return(t);
    }
    unknown.iAliasedType = 7;
    pool.Return(&unknown);
    if (unknown.references || pool.TakeNamed(7))
        return false;
    auto get = [&](int kind, unsigned flags, Texture* factoryResult) {
        return pool.Borrow(64, 32, 21, 0, flags, kind, [&] { return factoryResult; });
    };
    if (get(6, 0, &ordinary) != &ordinary || ordinary.references != 1)
        return false;
    pool.Return(&ordinary);
    pool.Return(&ordinary);
    if (get(9, 0, &reflection) != &reflection || get(22, 0, nullptr) ||
        get(45, 0x22, nullptr) != &ordinary || get(6, 0, nullptr) ||
        get(4, 0x200, &pinned) != &pinned)
        return false;
    pool.Return(&reflection);
    pool.Return(&ordinary);
    pool.Return(&pinned);
    pool.Update(true);
    pool.Update(false);
    if (reflection.references != 1 || ordinary.references != 1)
        return false;
    pool.Update(false);
    if (ordinary.references || reflection.references || pinned.references != 1)
        return false;
    pool.Clear();
    for (const auto& t : named)
        if (t.references)
            return false;
    return pinned.references == 0;
}

bool CheckWaterUploads(IDirect3DDevice9& device, bool ex)
{
    using FnvStartup::DX9RenderTexture;
    const auto luma = FnvStartup::DescribeDX9PixelFormat(D3DFMT_L16);
    if (luma.bits != 16 || luma.format != NiPixelFormat::FORMAT_ONE_CHANNEL ||
        luma.components[0].m_eComponent != NiPixelFormat::COMP_LUMA || luma.components[0].m_ucBits != 16)
        return false;
    for (unsigned n : {128u, 256u})
    {
        struct Test { unsigned height, stride; D3DFORMAT format; };
        const Test cases[] = {{1, 2, D3DFMT_L16}, {16, 16, D3DFMT_A32B32G32R32F},
                              {n, 4, D3DFMT_R32F}, {n, 16, D3DFMT_A32B32G32R32F}};
        for (const auto& item : cases)
        {
            DX9RenderTexture image;
            if (image.Create(device, n, item.height, item.format, false, false, 1, ex) ||
                !image.Create(device, n, item.height, item.format, false, false, 0, ex))
                return false;
            auto* tex = static_cast<IDirect3DTexture9*>(image.texture.get());
            D3DSURFACE_DESC desc{};
            if (tex->GetLevelCount() != 1 || FAILED(tex->GetLevelDesc(0, &desc)) ||
                desc.Format != item.format || desc.Usage || desc.MultiSampleType ||
                desc.Pool != (ex ? D3DPOOL_DEFAULT : D3DPOOL_MANAGED))
                return false;
            unsigned rows = 0;
            auto fill = [&rows](unsigned i, void* dest, unsigned bytes) {
                ++rows;
                std::memset(dest, (i + 73) & 255, bytes);
            };
            if (WaterFFT::UploadRows(*tex, n - 1, item.height, item.stride, fill) ||
                WaterFFT::UploadRows(*tex, n, item.height, 8, fill) ||
                !WaterFFT::UploadRows(*tex, n, item.height, item.stride, fill) || rows != item.height)
                return false;
            if (!ex)
            {
                D3DLOCKED_RECT read{};
                if (FAILED(tex->LockRect(0, &read, nullptr, D3DLOCK_READONLY)))
                    return false;
                bool match = true;
                for (unsigned row = 0; row < item.height; ++row)
                {
                    auto* p = static_cast<const unsigned char*>(read.pBits) + read.Pitch * row;
                    for (unsigned x = 0; x < n * item.stride; ++x)
                        if (p[x] != ((row + 73) & 255)) match = false;
                }
                if (FAILED(tex->UnlockRect(0)) || !match)
                    return false;
            }
        }
    }
    return true;
}

bool CheckOffscreen(IDirect3DDevice9& device, bool cube, bool ex)
{
    using FnvStartup::DX9RenderTexture;
    DX9RenderTexture target;
    constexpr auto format = D3DFMT_A8R8G8B8;
    if (target.Create(device, 8, 4, format, true, true, 0, ex) || target.texture ||
        !target.Create(device, 8, 8, format, cube, true, 0, ex))
        return false;
    IDirect3DSurface9* copy = nullptr;
    if (FAILED(device.CreateOffscreenPlainSurface(8, 8, format, D3DPOOL_SYSTEMMEM, &copy, nullptr)))
        return false;
    DX9RenderTexture::Surface owned(copy);
    for (unsigned i = 0; i < (cube ? 6u : 1u); ++i)
        if (FAILED(device.ColorFill(target.faces[i].get(), nullptr, 0xff123400u + i)))
            return false;
    for (unsigned i = 0; i < (cube ? 6u : 1u); ++i)
    {
        if (FAILED(device.GetRenderTargetData(target.faces[i].get(), copy)))
            return false;
        D3DLOCKED_RECT lock{};
        if (FAILED(copy->LockRect(&lock, nullptr, D3DLOCK_READONLY)))
            return false;
        auto color = *static_cast<const DWORD*>(lock.pBits);
        if (FAILED(copy->UnlockRect()) || color != 0xff123400u + i)
            return false;
    }
    return true;
}

bool CheckQueryCleanup(IDirect3DDevice9& device)
{
    bool pending[16]{};
    RenderQuery* first[16]{};
    RenderQuery* second[16]{};
    // Run real DX9 queries and leave both last slots occupied. The cleanup
    // must work for sparse banks, repeated pause and an absent device.
    bool ok = true;
    for (unsigned i : {0u, 14u, 15u})
    {
        pending[i] = true;
        first[i] = new RenderQuery(&device);
        second[i] = new RenderQuery(&device);
        for (auto* query : {first[i], second[i]})
            ok = ok && query->Valid() && SUCCEEDED(query->Begin()) && SUCCEEDED(query->End());
    }
    pending[8] = true;
    second[8] = new RenderQuery(nullptr);
    FnvStartup::ClearTargetQueries(pending, first, second);
    FnvStartup::ClearTargetQueries(pending, first, second);
    for (unsigned i = 0; i < 16; ++i)
    {
        const bool retained = i == 15;
        ok = ok && pending[i] == retained && bool(first[i]) == retained && bool(second[i]) == retained;
        delete first[i];
        delete second[i];
    }
    return ok;
}

int CheckDevice(HWND window, bool useEx)
{
    FnvStartup::DeviceRequest request{64, 64, 8, window, window, D3DADAPTER_DEFAULT,
        0, 3, D3DFMT_UNKNOWN, 3, 0, 0, 0, 60, useEx};
    const FnvStartup::DisplayRequirements requirements{true, false, 0x103, 0x101};
    bool resized = false;
    if (FAILED(FnvStartup::ValidateDisplay(request, requirements, resized)) || resized)
        return 4;
    D3DADAPTER_IDENTIFIER9 adapter{};
    if (FAILED(FnvStartup::ReadAdapterIdentity(request.adapter, adapter)) || !adapter.Description[0])
        return 5;
    auto bad = request;
    bad.adapter = ~0u;
    if (SUCCEEDED(FnvStartup::ValidateDisplay(bad, requirements, resized)))
        return 6;
    FnvStartup::NativeRenderDevice native;
    const HRESULT hr = FnvStartup::CreateD3D9Device(request, native);
    if (FAILED(hr))
    {
        std::printf("D3D9%s device creation failed: 0x%08lX\n", useEx ? "Ex" : "", static_cast<unsigned long>(hr));
        return 1;
    }
    const auto& present = native.presentation;
    if (native.isEx != useEx || !present.Windowed || present.hDeviceWindow != window ||
        present.BackBufferWidth != 64 || present.BackBufferHeight != 64 || present.BackBufferCount != 1 ||
        present.FullScreen_RefreshRateInHz != 0 || present.PresentationInterval != D3DPRESENT_INTERVAL_IMMEDIATE ||
        !present.EnableAutoDepthStencil || present.AutoDepthStencilFormat == D3DFMT_UNKNOWN)
        return 2;

    FnvStartup::ImplicitRenderTargets targets;
    if (FAILED(targets.Acquire(native)) || !targets.Color() || !targets.Depth() ||
        targets.ColorDescription().Format != present.BackBufferFormat ||
        targets.DepthDescription().Format != present.AutoDepthStencilFormat ||
        targets.ColorDescription().Width != 64 || targets.ColorDescription().Height != 64 ||
        targets.DepthDescription().Width != 64 || targets.DepthDescription().Height != 64 ||
        SUCCEEDED(targets.Acquire(native)))
        return 7;
    FnvStartup::ImplicitRenderTargets owned(std::move(targets));
    if (targets.Color() || targets.Depth() || !owned.Color() || !owned.Depth())
        return 8;

    const auto color = FnvStartup::DescribeDX9PixelFormat(owned.ColorDescription().Format);
    const auto depth = FnvStartup::DescribeDX9PixelFormat(owned.DepthDescription().Format);
    const auto rgb565 = FnvStartup::DescribeDX9PixelFormat(D3DFMT_R5G6B5);
    const auto d24s8 = FnvStartup::DescribeDX9PixelFormat(D3DFMT_D24S8);
    if (color.format != NiPixelFormat::FORMAT_RGB || color.bits != 32 ||
        color.components[3].m_eComponent != NiPixelFormat::COMP_PADDING ||
        depth.format != NiPixelFormat::FORMAT_DEPTH_STENCIL ||
        rgb565.components[1].m_eComponent != NiPixelFormat::COMP_GREEN || rgb565.components[1].m_ucBits != 6 ||
        d24s8.components[0].m_eComponent != NiPixelFormat::COMP_STENCIL || d24s8.components[0].m_ucBits != 8 ||
        d24s8.components[1].m_eComponent != NiPixelFormat::COMP_DEPTH || d24s8.components[1].m_ucBits != 24)
        return 14;

    IDirect3DDevice9& device = *native.device;
    if (!CheckWaterUploads(device, useEx))
        return 18;
    std::printf("D3D9%s: eight utility textures: %s passed\n", useEx ? "Ex" : "",
                useEx ? "default pool uploads" : "managed uploads and readbacks");
    if (!CheckOffscreen(device, false, useEx) || !CheckOffscreen(device, true, useEx))
        return 17;
    std::printf("D3D9%s: independent 2D and six cube face readbacks passed\n", useEx ? "Ex" : "");
    IDirect3DSurface9* copy = nullptr;
    DWORD rgb24 = 0;
    HRESULT status = device.Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
                                  0xff000000 | expectedPixel, 1.0f, 0);
    if (SUCCEEDED(status))
        status = device.CreateOffscreenPlainSurface(64, 64, present.BackBufferFormat, D3DPOOL_SYSTEMMEM, &copy, nullptr);
    if (SUCCEEDED(status))
        status = device.GetRenderTargetData(owned.Color(), copy);
    D3DLOCKED_RECT pixels{};
    if (SUCCEEDED(status) && SUCCEEDED(status = copy->LockRect(&pixels, nullptr, D3DLOCK_READONLY)))
    {
        rgb24 = *static_cast<const DWORD*>(pixels.pBits) & 0x00ffffff;
        status = copy->UnlockRect();
    }
    if (copy)
        copy->Release();
    if (FAILED(status) || rgb24 != expectedPixel)
    {
        std::printf("D3D9%s clear/readback failed: status=0x%08lX RGB=%06lX\n",
                    useEx ? "Ex" : "", static_cast<unsigned long>(status), rgb24);
        return 3;
    }
    owned.Release();
    if (owned.Color() || owned.Depth() || owned.ColorDescription().Width || FAILED(owned.Acquire(native)))
        return 9;
    // A query around an empty draw span must complete with zero visible
    // samples, not an invented result or an indefinitely pending query.
    {
        RenderQuery query(&device);
        if (!query.Valid() || FAILED(device.BeginScene()) || FAILED(query.Begin()) ||
            FAILED(query.End()) || FAILED(device.EndScene()))
            return 12;
        unsigned samples = ~0u;
        bool ready = false;
        for (unsigned attempt = 0; attempt < 100 && !ready; ++attempt)
        {
            ready = query.GetResult(samples, true);
            if (!ready)
                ::Sleep(1);
        }
        if (!ready || samples)
            return 13;
    }
    if (FAILED(device.BeginScene()) || !CheckQueryCleanup(device) || FAILED(device.EndScene()))
        return 16;
    auto noDepthRequest = request;
    noDepthRequest.flags |= 1;
    FnvStartup::NativeRenderDevice noDepth;
    FnvStartup::ImplicitRenderTargets colorOnly;
    if (FAILED(FnvStartup::CreateD3D9Device(noDepthRequest, noDepth)) ||
        FAILED(colorOnly.Acquire(noDepth)) || !colorOnly.Color() || colorOnly.Depth())
        return 11;
    std::printf("D3D9%s: 64x64 clear/readback RGB=%06lX, implicit targets and occlusion query passed\n",
                useEx ? "Ex" : "", rgb24);
    return 0;
}
}

int main()
{
    std::printf("Native Windows %u-bit D3D9 test\n", unsigned(sizeof(void*) * 8));
    if (!CheckTexturePool())
        return 16;
    std::puts("Render targets: five buckets, matching, aging and ownership passed");
    if (!CheckCallbacks())
        return 15;
    std::puts("Device callbacks: typed data, before/after, removal, and failure propagation passed");
    HWND window = ::CreateWindowExW(0, L"STATIC", L"Native D3D9 smoke", WS_OVERLAPPEDWINDOW,
                                    0, 0, 128, 128, nullptr, nullptr, ::GetModuleHandleW(nullptr), nullptr);
    if (!window)
        return 10;
    int native = CheckDevice(window, false);
    int ex = CheckDevice(window, true);
    ::DestroyWindow(window);
    return native ? native : ex;
}
