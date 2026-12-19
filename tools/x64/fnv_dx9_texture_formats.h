#pragma once

#include "fnv_dx9_pixel_format.h"
#include <array>

namespace FnvStartup {

// PC 0x00e6dfc0. These are format-table indices, distinct from D3DFORMAT
// values and from the pixel-layout preference enum on NiTexture.
constexpr D3DFORMAT TextureFormatOrder[] = {
    D3DFMT_X1R5G5B5, D3DFMT_R5G6B5, D3DFMT_X8R8G8B8, D3DFMT_A1R5G5B5,
    D3DFMT_A4R4G4B4, D3DFMT_A8R8G8B8, D3DFMT_UNKNOWN, D3DFMT_UNKNOWN,
    D3DFMT_DXT1, D3DFMT_DXT3, D3DFMT_DXT5, D3DFMT_V8U8, D3DFMT_L6V5U5,
    D3DFMT_X8L8V8U8, D3DFMT_L8, D3DFMT_A8, D3DFMT_R16F, D3DFMT_G16R16F,
    D3DFMT_A16B16G16R16F, D3DFMT_R32F, D3DFMT_G32R32F, D3DFMT_A32B32G32R32F
};

inline void InitTextureFormat(unsigned slot, NiPixelFormat& format)
{
    using P = NiPixelFormat;
    const D3DFORMAT d3d = TextureFormatOrder[slot];
    InitDX9PixelFormat(d3d, format);
    format.m_uiExtraData = slot;
    const auto empty = DX9Component(P::COMP_EMPTY, 0, P::REP_UNKNOWN);
    const auto padding = [](unsigned char bits) { return DX9Component(P::COMP_PADDING, bits, P::REP_UNKNOWN); };
    auto set = [&](P::Format kind, unsigned char bits, P::NiComponentSpec c0, P::NiComponentSpec c1,
                   P::NiComponentSpec c2, P::NiComponentSpec c3) {
        format.m_eFormat = kind;
        format.m_ucBitsPerPixel = bits;
        format.m_akComponents[0] = c0;
        format.m_akComponents[1] = c1;
        format.m_akComponents[2] = c2;
        format.m_akComponents[3] = c3;
    };
    switch (d3d)
    {
    case D3DFMT_X1R5G5B5: format.m_akComponents[3] = padding(1); break;
    case D3DFMT_X8R8G8B8: format.m_akComponents[3] = padding(8); break;
    case D3DFMT_DXT1:
    case D3DFMT_DXT3:
    case D3DFMT_DXT5:
        set(slot == 8 ? P::FORMAT_DXT1 : slot == 9 ? P::FORMAT_DXT3 : P::FORMAT_DXT5,
            0, DX9Component(P::COMP_COMPRESSED, 0, P::REP_COMPRESSED), empty, empty, empty);
        break;
    case D3DFMT_V8U8:
        set(P::FORMAT_BUMP, 16, DX9Component(P::COMP_OFFSET_U, 8), DX9Component(P::COMP_OFFSET_V, 8), empty, empty);
        break;
    case D3DFMT_L6V5U5:
        set(P::FORMAT_BUMPLUMA, 16, DX9Component(P::COMP_OFFSET_U, 5), DX9Component(P::COMP_OFFSET_V, 5),
            {P::COMP_LUMA, P::REP_FIXED, 6, false, 0}, {P::COMP_EMPTY, P::REP_UNKNOWN, 0, false, 0});
        break;
    case D3DFMT_X8L8V8U8:
        set(P::FORMAT_BUMPLUMA, 32, DX9Component(P::COMP_OFFSET_U, 8), DX9Component(P::COMP_OFFSET_V, 8),
            {P::COMP_LUMA, P::REP_FIXED, 8, false, 0}, {P::COMP_PADDING, P::REP_UNKNOWN, 8, false, 0});
        break;
    case D3DFMT_L8:
        set(P::FORMAT_ONE_CHANNEL, 8, DX9Component(P::COMP_INTENSITY, 8), empty, empty, empty);
        break;
    default: break;
    }
}

struct DX9TextureFormats {
    struct Capabilities {
        bool supported[sizeof(TextureFormatOrder) / sizeof(*TextureFormatOrder)]{};
        std::array<NiPixelFormat, sizeof(TextureFormatOrder) / sizeof(*TextureFormatOrder)> formats;
        const NiPixelFormat* Find(unsigned slot) const
        {
            return slot < formats.size() && supported[slot] ? &formats[slot] : nullptr;
        }
    };
    std::array<Capabilities, 4> tables;

    bool Initialize(IDirect3D9& api, unsigned adapter, D3DDEVTYPE type, D3DFORMAT frameFormat)
    {
        // 0x00e6e59e is CheckDeviceFormat (IDirect3D9 slot 10), not a
        // device texture allocation. The PC probes zero usage for both
        // tables of either resource type; its 0/1 argument is unused.
        for (unsigned i = 0; i < tables.size(); ++i)
        {
            auto& table = tables[i];
            const auto resource = i < 2 ? D3DRTYPE_TEXTURE : D3DRTYPE_CUBETEXTURE;
            for (unsigned slot = 0; slot < table.formats.size(); ++slot)
            {
                const auto d3d = TextureFormatOrder[slot];
                table.supported[slot] = d3d != D3DFMT_UNKNOWN &&
                    api.CheckDeviceFormat(adapter, type, frameFormat, 0, resource, d3d) == D3D_OK;
                if (table.supported[slot])
                    InitTextureFormat(slot, table.formats[slot]);
            }
        }
        return Preferred(0) != nullptr;
    }

    const NiPixelFormat* Preferred(unsigned table) const // 0x00e6c550
    {
        constexpr unsigned order[]{1, 0, 2, 4, 3, 5};
        if (table < tables.size())
            for (auto slot : order)
                if (const auto* format = tables[table].Find(slot))
                    return format;
        return nullptr;
    }
};

}
