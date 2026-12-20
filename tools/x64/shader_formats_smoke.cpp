#include "BSShaderLevels.inl"
#include <cassert>
#include <cstdio>
#include <cstring>
#include "shader_format_bodies.inl"

extern const NiPixelFormat gNiPoint3StartupSrc;
extern NiPixelFormat gNiPoint3StartupDst;

static void CheckFormat(const NiPixelFormat& format, bool blueFirst, bool alpha)
{
    static_assert(sizeof(NiPixelFormat) == 68, "PC pixel descriptor");
    // PC descriptors 011aaac8, 011aa2a0 and 011aa2e8, including padding.
    const unsigned expected[] = {
        alpha ? 0x2001u : 0x1801u, alpha ? 1u : 0u, 0, 0xffffffffu, 0,
        blueFirst ? 2u : 0u, 0, 0x108,
        1, 0, 0x108,
        blueFirst ? 0u : 2u, 0, 0x108,
        alpha ? 3u : 19u, alpha ? 0u : 5u, alpha ? 0x108u : 0x100u
    };
    static_assert(sizeof(expected) == sizeof(format), "Check all bytes");
    assert(std::memcmp(&format, expected, sizeof(expected)) == 0);
}

static void CheckLegacyFormats()
{
    using F = NiPixelFormat;
    struct Sample {
        F::Format format;
        unsigned char bits;
        unsigned masks[4];
        const F* result;
    };
    const Sample samples[] = {
        {F::FORMAT_RGB, 16, {0xf800, 0x7e0, 0x1f, 0}, &DAT_011aa8d0},
        {F::FORMAT_RGB, 24, {0xff, 0xff00, 0xff0000, 0}, &DAT_011aa2e8},
        {F::FORMAT_RGB, 24, {0xff0000, 0xff00, 0xff, 0}, &DAT_011aaa80},
        {F::FORMAT_RGBA, 16, {0x1f, 0x3e0, 0x7c00, 0x8000}, &DAT_011aa330},
        {F::FORMAT_RGBA, 16, {0x7c00, 0x3e0, 0x1f, 0x8000}, &DAT_011aa3c0},
        {F::FORMAT_RGBA, 16, {0xf00, 0xf0, 0xf, 0xf000}, &DAT_011aa9f0},
        {F::FORMAT_RGBA, 32, {0xff0000, 0xff00, 0xff, 0xff000000}, &DAT_011aaac8},
        {F::FORMAT_RGBA, 32, {}, &gNiPoint3StartupSrc},
        {F::FORMAT_PAL, 8, {}, &DAT_011aa210},
        {F::FORMAT_PALALPHA, 8, {}, &DAT_011aa258},
        {F::FORMAT_DXT1, 4, {}, &DAT_011aa498},
        {F::FORMAT_DXT3, 8, {}, &DAT_011aa4e0},
        {F::FORMAT_DXT5, 8, {}, &DAT_011aa528},
        {F::FORMAT_BUMP, 16, {}, &DAT_011aa408},
        {F::FORMAT_BUMPLUMA, 32, {}, &DAT_011aa450},
        {F::FORMAT_RGB, 16, {}, nullptr},
        {F::FORMAT_RGB, 24, {}, nullptr},
        {F::FORMAT_RGBA, 16, {}, nullptr},
        {F::FORMAT_RGBA, 24, {}, nullptr},
        {F::FORMAT_PAL, 16, {}, nullptr},
        {F::FORMAT_PALALPHA, 4, {}, nullptr},
        {F::FORMAT_RGB24NONINTERLEAVED, 24, {}, nullptr},
    };
    for (auto sample : samples) {
        F result(F::ByteLayout::BGRA);
        std::memset(&result, 0xa5, sizeof(result));
        result.NiPixelFormat_ConvertOldPixelFormat(sample.format, sample.bits, sample.masks);
        if (sample.result)
            assert(!std::memcmp(&result, sample.result, sizeof(result)));
        else {
            assert(result.m_eFormat == F::FORMAT_UNKNOWN && result.m_ucBitsPerPixel == sample.bits);
            assert(result.m_uiObjectFlags == 1 && result.m_eTiling == F::TILE_NONE);
            assert(result.m_uiRendererHint == 0xffffffff && !result.m_uiExtraData);
            unsigned char preserved[sizeof(result.m_akComponents)];
            std::memset(preserved, 0xa5, sizeof(preserved));
            assert(!std::memcmp(preserved, result.m_akComponents, sizeof(preserved)));
        }
    }
    assert(DAT_011aa330.m_akComponents[3].m_ucBits == 4);
    assert(!DAT_011aa498.m_ucBitsPerPixel && !DAT_011aa4e0.m_ucBitsPerPixel && !DAT_011aa528.m_ucBitsPerPixel);
    std::puts("Win32 legacy conversion: all 15 formats and 7 unknown cases passed.");
}

static void CheckAttenuation(bool invert)
{
    unsigned char data[128 * 128 * 3 + 2];
    std::memset(data, 0xa5, sizeof(data));
    BSShaderLevels::pixel = invert ? 2 : 1;
    BSShaderLevels::renderer = invert ? 1 : 2;
    FillAttenuation(data + 1);
    assert(data[0] == 0xa5 && data[sizeof(data) - 1] == 0xa5);

    for (int y = 0; y < 128; ++y)
        for (int x = 0; x < 128; ++x) {
            const float dx = (2 * x - 127) / 127.0f;
            const float dy = (2 * y - 127) / 127.0f;
            const float r2 = dx * dx + dy * dy;
            const float value = r2 > 1.0f ? 1.0f : r2;
            const unsigned char shade = static_cast<unsigned char>((invert ? 1.0f - value : value) * 255.0f);
            for (unsigned c = 0; c < 3; ++c)
                assert(data[1 + 3 * (128 * y + x) + c] == shade);
        }
}

int main()
{
    CheckLegacyFormats();
    CheckFormat(DAT_011aaac8, true, true);
    CheckFormat(DAT_011aa2e8, false, false);
    CheckFormat(gNiPoint3StartupSrc, false, true);
    CheckFormat(gNiPoint3StartupDst, false, true);
    gNiPoint3StartupDst.m_uiRendererHint = 42;
    CheckFormat(gNiPoint3StartupSrc, false, true);
    const unsigned prefs[] = {6, 3, 2};
    static_assert(sizeof(prefs) == sizeof(DAT_011a9598), "PC texture preferences");
    assert(std::memcmp(prefs, &DAT_011a9598, sizeof(prefs)) == 0);
    CheckAttenuation(false);
    CheckAttenuation(true);
    std::puts("Win32: 3 pixel formats, renderer copy, preferences and 2 x 16384 attenuation pixels passed.");
}
