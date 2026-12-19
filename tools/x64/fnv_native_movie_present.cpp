#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d9.h>

#include "fnv_native_movie.h"

#include <algorithm>
#include <cstring>
#include <limits>
#include <string_view>

namespace FnvMovie {
Rect Layout(unsigned width, unsigned height, unsigned movieWidth, unsigned movieHeight, bool letterbox)
{
    constexpr auto maximum = static_cast<unsigned>(std::numeric_limits<long>::max());
    if (!width || !height || !movieWidth || !movieHeight || width > maximum || height > maximum)
        return {};
    auto w = width;
    auto h = height;
    if (letterbox) {
        const auto a = static_cast<std::uint64_t>(width) * movieHeight;
        const auto b = static_cast<std::uint64_t>(height) * movieWidth;
        if (a > b)
            w = std::max(1u, static_cast<unsigned>(b / movieHeight));
        else if (a < b)
            h = std::max(1u, static_cast<unsigned>(a / movieWidth));
    }
    const auto left = (width - w) / 2;
    const auto top = (height - h) / 2;
    return {static_cast<long>(left), static_cast<long>(top),
            static_cast<long>(left + w), static_cast<long>(top + h)};
}

std::vector<std::string> SplitSequence(const char* names)
{
    std::vector<std::string> result;
    std::string_view input(names ? names : "");
    constexpr std::string_view whitespace = " \t\r\n";
    while (!input.empty()) {
        const auto comma = input.find(',');
        auto token = input.substr(0, comma);
        const auto first = token.find_first_not_of(whitespace);
        if (first != std::string_view::npos)
            result.emplace_back(token.substr(first, token.find_last_not_of(whitespace) - first + 1));
        if (comma == std::string_view::npos)
            break;
        input.remove_prefix(comma + 1);
    }
    return result;
}

namespace {
struct ReleaseSurface {
    void operator()(IDirect3DSurface9* surface) const noexcept { surface->Release(); }
};
using Surface = std::unique_ptr<IDirect3DSurface9, ReleaseSurface>;
}

struct Presenter::Impl {
    IDirect3DDevice9* device = nullptr; // owned by the job
    unsigned width = 0;
    unsigned height = 0;
    D3DFORMAT format = D3DFMT_UNKNOWN;
    Surface upload;
    Surface blit;

    HRESULT Ensure(IDirect3DDevice9* target, unsigned w, unsigned h, D3DFORMAT f)
    {
        if (upload && blit && device == target && width == w && height == h && format == f)
            return S_OK;
        IDirect3DSurface9* sys = nullptr;
        HRESULT status = target->CreateOffscreenPlainSurface(w, h, f, D3DPOOL_SYSTEMMEM, &sys, nullptr);
        if (FAILED(status))
            return status;
        Surface nextUpload(sys);
        IDirect3DSurface9* gpu = nullptr;
        status = target->CreateRenderTarget(w, h, f, D3DMULTISAMPLE_NONE, 0, FALSE, &gpu, nullptr);
        if (FAILED(status))
            return status;
        upload = std::move(nextUpload);
        blit.reset(gpu);
        device = target;
        width = w;
        height = h;
        format = f;
        return S_OK;
    }
};

Presenter::Presenter() : impl_(std::make_unique<Impl>()) {}
Presenter::~Presenter() = default;

void Presenter::Reset() noexcept { *impl_ = {}; }

long Presenter::Draw(IDirect3DDevice9* device, const Frame& frame, bool letterbox, bool present)
{
    if (!device || !frame.width || !frame.height || frame.width > 4096 || frame.height > 4096)
        return E_INVALIDARG;
    const auto stride = static_cast<std::size_t>(frame.width) * 4;
    if (frame.bgra.size() != stride * frame.height)
        return E_INVALIDARG;
    IDirect3DSurface9* backBuffer = nullptr;
    HRESULT status = device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuffer);
    if (FAILED(status))
        return status;
    Surface back(backBuffer);
    D3DSURFACE_DESC desc{};
    status = back->GetDesc(&desc);
    if (FAILED(status))
        return status;
    const auto format = desc.Format == D3DFMT_A8R8G8B8 ? D3DFMT_A8R8G8B8 : D3DFMT_X8R8G8B8;
    status = impl_->Ensure(device, frame.width, frame.height, format);
    if (FAILED(status))
        return status;

    D3DLOCKED_RECT locked{};
    status = impl_->upload->LockRect(&locked, nullptr, 0);
    if (FAILED(status))
        return status;
    if (!locked.pBits || locked.Pitch < 0 || static_cast<std::size_t>(locked.Pitch) < stride) {
        impl_->upload->UnlockRect();
        return D3DERR_INVALIDCALL;
    }
    auto* pixels = static_cast<unsigned char*>(locked.pBits);
    for (unsigned y = 0; y < frame.height; ++y)
        std::memcpy(pixels + static_cast<std::size_t>(locked.Pitch) * y, frame.bgra.data() + stride * y, stride);
    status = impl_->upload->UnlockRect();
    if (FAILED(status))
        return status;
    status = device->UpdateSurface(impl_->upload.get(), nullptr, impl_->blit.get(), nullptr);
    if (FAILED(status))
        return status;

    const Rect view = Layout(desc.Width, desc.Height, frame.width, frame.height, letterbox);
    if (view.right <= view.left || view.bottom <= view.top)
        return E_INVALIDARG;
    RECT area{view.left, view.top, view.right, view.bottom};
    if (view.left || view.top || static_cast<unsigned>(view.right) != desc.Width ||
        static_cast<unsigned>(view.bottom) != desc.Height) {
        status = device->ColorFill(back.get(), nullptr, D3DCOLOR_XRGB(0, 0, 0));
        if (FAILED(status))
            return status;
    }
    status = device->StretchRect(impl_->blit.get(), nullptr, back.get(), &area, D3DTEXF_LINEAR);
    if (FAILED(status))
        status = device->StretchRect(impl_->blit.get(), nullptr, back.get(), &area, D3DTEXF_NONE);
    if (FAILED(status) || !present)
        return status;
    return device->Present(nullptr, nullptr, nullptr, nullptr);
}
}
