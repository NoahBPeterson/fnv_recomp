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
