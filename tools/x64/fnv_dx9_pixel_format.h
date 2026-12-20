#pragma once

#include <d3d9.h>
#pragma warning(push)
#pragma warning(disable: 4201) // NiPixelFormat's overlapping legacy field views
#include "NiPixelFormat.h"
#pragma warning(pop)

namespace FnvStartup {

// PC 0x00e7c1e0. The original copies a static NiPixelFormat, replaces
// the renderer hint with D3DFORMAT, and clears the extra-data field.
// Component order is the order in the PC descriptors, not the format name.
struct DX9PixelFormat {
    using P = NiPixelFormat;
    using C = P::NiComponentSpec;

    P::Format format;
    unsigned char bits;
    C components[4];
};

constexpr DX9PixelFormat::C DX9Component(NiPixelFormat::Component component,
    unsigned char bits, NiPixelFormat::Representation rep = NiPixelFormat::REP_FIXED) noexcept
{
    return {component, rep, bits, true, 0};
}

inline DX9PixelFormat DescribeDX9PixelFormat(D3DFORMAT format) noexcept
{
    using P = NiPixelFormat;
    constexpr auto empty = DX9Component(P::COMP_EMPTY, 0, P::REP_UNKNOWN);
    const auto rgb = [](unsigned char bits, unsigned char r, unsigned char g, unsigned char b,
                        DX9PixelFormat::C last = DX9Component(P::COMP_EMPTY, 0, P::REP_UNKNOWN)) {
        return DX9PixelFormat{last.m_eComponent == P::COMP_ALPHA ? P::FORMAT_RGBA : P::FORMAT_RGB, bits,
            {DX9Component(P::COMP_BLUE, b), DX9Component(P::COMP_GREEN, g), DX9Component(P::COMP_RED, r), last}};
    };
    const auto floating = [=](unsigned char bits, unsigned char channels, P::Representation representation) {
        return DX9PixelFormat{channels == 4 ? P::FORMAT_RGBA : channels == 2 ? P::FORMAT_TWO_CHANNEL : P::FORMAT_ONE_CHANNEL,
            static_cast<unsigned char>(bits * channels),
            {DX9Component(P::COMP_RED, bits, representation),
             channels >= 2 ? DX9Component(P::COMP_GREEN, bits, representation) : empty,
             channels == 4 ? DX9Component(P::COMP_BLUE, bits, representation) : empty,
             channels == 4 ? DX9Component(P::COMP_ALPHA, bits, representation) : empty}};
    };
    const auto depth = [](unsigned char bits) { return DX9Component(P::COMP_DEPTH, bits); };
    const auto stencil = [](unsigned char bits) { return DX9Component(P::COMP_STENCIL, bits); };
    const auto pad = [](unsigned char bits) { return DX9Component(P::COMP_PADDING, bits, P::REP_UNKNOWN); };
    const auto alpha = [](unsigned char bits) { return DX9Component(P::COMP_ALPHA, bits); };
    switch (format)
    {
    case D3DFMT_R8G8B8:        return rgb(24, 8, 8, 8);
    case D3DFMT_A8R8G8B8:      return rgb(32, 8, 8, 8, alpha(8));
    case D3DFMT_X8R8G8B8:      return rgb(32, 8, 8, 8, pad(8));
    case D3DFMT_R5G6B5:        return rgb(16, 5, 6, 5);
    case D3DFMT_X1R5G5B5:      return rgb(16, 5, 5, 5, pad(1));
    case D3DFMT_A1R5G5B5:      return rgb(16, 5, 5, 5, alpha(1));
    case D3DFMT_A4R4G4B4:      return rgb(16, 4, 4, 4, alpha(4));
    case D3DFMT_X4R4G4B4:      return rgb(16, 4, 4, 4, DX9Component(P::COMP_PADDING, 4));
    case D3DFMT_R3G3B2:        return rgb(10, 3, 3, 2, pad(2));
    case D3DFMT_A8R3G3B2:      return rgb(16, 3, 3, 2, alpha(8));
    case D3DFMT_A8:            return {P::FORMAT_ONE_CHANNEL, 8, {alpha(8), empty, empty, empty}};
    case D3DFMT_L16:           return {P::FORMAT_ONE_CHANNEL, 16, {DX9Component(P::COMP_LUMA, 16), empty, empty, empty}};
    case D3DFMT_R16F:          return floating(16, 1, P::REP_HALF);
    case D3DFMT_G16R16F:       return floating(16, 2, P::REP_HALF);
    case D3DFMT_A16B16G16R16:  // PC uses the same descriptor as the half-float format.
    case D3DFMT_A16B16G16R16F: return floating(16, 4, P::REP_HALF);
    case D3DFMT_R32F:          return floating(32, 1, P::REP_FLOAT);
    case D3DFMT_G32R32F:       return floating(32, 2, P::REP_FLOAT);
    case D3DFMT_A32B32G32R32F: return floating(32, 4, P::REP_FLOAT);
    case D3DFMT_D16:
    case D3DFMT_D16_LOCKABLE:  return {P::FORMAT_DEPTH_STENCIL, 16, {depth(16), empty, empty, empty}};
    case D3DFMT_D32:           return {P::FORMAT_DEPTH_STENCIL, 32, {depth(32), empty, empty, empty}};
    case D3DFMT_D15S1:         return {P::FORMAT_DEPTH_STENCIL, 16, {stencil(1), depth(15), empty, empty}};
    case D3DFMT_D24S8:         return {P::FORMAT_DEPTH_STENCIL, 32, {stencil(8), depth(24), empty, empty}};
    case D3DFMT_D24X8:         return {P::FORMAT_DEPTH_STENCIL, 32, {DX9Component(P::COMP_PADDING, 8), depth(24), empty, empty}};
    case D3DFMT_D24X4S4:       return {P::FORMAT_DEPTH_STENCIL, 32, {stencil(4), DX9Component(P::COMP_PADDING, 4), depth(24), empty}};
    case D3DFMT_D32F_LOCKABLE:
    case D3DFMT_D24FS8:        return {P::FORMAT_ONE_CHANNEL, 32, {pad(32), empty, empty, empty}};
    default:                   return {P::FORMAT_ONE_CHANNEL, 0, {pad(0), empty, empty, empty}};
    }
}

inline void InitDX9PixelFormat(D3DFORMAT format, NiPixelFormat& destination) noexcept
{
    const auto source = DescribeDX9PixelFormat(format);
    destination.m_uiObjectFlags = 1;
    destination.m_ucBitsPerPixel = source.bits;
    destination.unk02 = 0;
    destination.m_eFormat = source.format;
    destination.m_eTiling = NiPixelFormat::TILE_NONE;
    destination.m_uiRendererHint = static_cast<unsigned>(format);
    destination.m_uiExtraData = 0;
    for (unsigned i = 0; i < 4; ++i)
        destination.m_akComponents[i] = source.components[i];
}

}
