#pragma once
#include <d3d9.h>
#include <array>
#include <memory>

namespace FnvStartup {
struct ReleaseTargetResource
{
    template<class T> void operator()(T* ref) const { ref->Release(); }
};

struct DX9RenderTexture
{
    using Surface = std::unique_ptr<IDirect3DSurface9, ReleaseTargetResource>;
    std::unique_ptr<IDirect3DBaseTexture9, ReleaseTargetResource> texture;
    std::array<Surface, 6> faces;
    Surface multisample;

    // Ownership only transfers to the renderer if every requested face
    // and the optional, separate multisample render surface were created.
    bool Create(IDirect3DDevice9& device, unsigned width, unsigned height, D3DFORMAT format,
                bool cube, bool renderTarget, unsigned preference, bool ex)
    {
        if (texture || !width || !height || preference > 3 || (cube && (width != height || preference)))
            return false;
        // E8FE92: +40 specifies render usage. The PC creates a single
        // level even for render targets. Cubes are always renderable.
        if (!cube && !renderTarget && preference)
            return false;
        const DWORD usage = cube || renderTarget ? D3DUSAGE_RENDERTARGET : 0;
        const auto pool = usage || ex ? D3DPOOL_DEFAULT : D3DPOOL_MANAGED;
        const unsigned levels = 1;
        DX9RenderTexture fresh;
        if (cube)
        {
            IDirect3DCubeTexture9* map = nullptr;
            if (FAILED(device.CreateCubeTexture(width, levels, usage, format, D3DPOOL_DEFAULT, &map, nullptr)))
                return false;
            fresh.texture.reset(map);
            for (unsigned i = 0; i != 6; ++i)
            {
                IDirect3DSurface9* surface = nullptr;
                if (FAILED(map->GetCubeMapSurface(static_cast<D3DCUBEMAP_FACES>(i), 0, &surface)))
                    return false;
                fresh.faces[i].reset(surface);
            }
        }
        else
        {
            IDirect3DTexture9* image = nullptr;
            if (FAILED(device.CreateTexture(width, height, levels, usage, format, pool, &image, nullptr)))
                return false;
            fresh.texture.reset(image);
            IDirect3DSurface9* surface = nullptr;
            if (FAILED(image->GetSurfaceLevel(0, &surface)))
                return false;
            fresh.faces[0].reset(surface);
            if (preference)
            {
                auto samples = static_cast<D3DMULTISAMPLE_TYPE>(1u << preference);
                IDirect3DSurface9* msaa = nullptr;
                if (FAILED(device.CreateRenderTarget(width, height, format, samples, 0, FALSE, &msaa, nullptr)))
                    return false;
                fresh.multisample.reset(msaa);
            }
        }
        *this = std::move(fresh);
        return true;
    }
};
} // namespace FnvStartup
