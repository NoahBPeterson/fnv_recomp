// Keep the viewer's const-char array methods separate from the map
// specializations used by the cube stream translation unit.
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <cassert>
#include <cstdio>
#include <cstring>
#define FNV64_NITARRAY_INLINE_BODIES
#include <fnv_native_tes_array.inl>
#include "NiTexturingProperty.h"
#include "NiTextureViewerStrings.h"
#include "NiViewerStrings.h"
#include <fnv_native_allocator.h>

static void CheckLine(const char* actual, const char* expected)
{
    assert(actual && !std::strcmp(actual, expected));
    _NiFree_00aa10f0(const_cast<char*>(actual));
}

// Exercise the real slot on an unloaded property and the sparse 100-byte
// property used by the cube tests. No controller is attached yet.
void CheckTextureViewer(NiObject* object, NiTexture* red, NiTexture* blue, NiTexture* shader)
{
    const unsigned count = red ? 41 : 8;
    NiViewerStringsArray lines(0, 2);
    object->GetViewerStrings(&lines);
    assert(lines.m_usSize == count && lines.m_usESize == count);
    unsigned i = 0;
    auto line = [&](const char* expected) {
        assert(i < count);
        CheckLine(lines.m_pBase[i++], expected);
    };
    char address[64];
    sprintf_s(address, "this = %p", static_cast<void*>(object));
    line("--- NiObject ---");
    line(address);
    line("m_uiRefCount = 1");
    line("--- NiObjectNET ---");
    line("m_kName = NULL");
    line("--- NiProperty ---");
    line("--- NiTexturingProperty ---");
    line("ApplyMode  = 2");
    if (!red)
        return;
    auto details = [&](NiTexture* texture) {
        sprintf_s(address, "m_spTexture  = %p", static_cast<void*>(texture));
        line(address);
        line("Clamp Mode  = WRAP_S_WRAP_T");
        line("Filter Mode = FILTER_BILERP");
        line("Texture Coord Index  = 0");
    };
    line("MultiTexture Base Map = 0");
    details(red);
    line("MultiTexture Bump Map = 5");
    line("m_fLumaScale = 1.5");
    line("m_fLumaOffset = -1");
    line("m_fBumpMat00 = 2");
    line("m_fBumpMat01 = 3");
    line("m_fBumpMat10 = 4");
    line("m_fBumpMat11 = 5");
    details(blue);
    line("MultiTexture Parallax Map = 7");
    line("m_fParallaxOffset = -0.75");
    details(red);
    line("MultiTexture Decal Map 0 = 8");
    details(blue);
    line("Shader Map = 1");
    line("m_uiID = 4279383126");
    details(shader);
    assert(i == count);

    CheckLine(BuildTextureAddressModeString("x", -1), "x = UNKNOWN!!!");
    CheckLine(BuildTextureAddressModeString("x", 0), "x = CLAMP_S_CLAMP_T");
    CheckLine(BuildFilterModeString("x", 5), "x = FILTER_BILERP_MIPNEAREST");
    CheckLine(BuildFilterModeString("x", 7), "x = FILTER_MAGLERP_MINANISO");
    CheckLine(BuildFilterModeString("x", 8), "x = UNKNOWN!!!");
    std::puts("Win32 texture viewers: 8 default and 41 sparse lines, mode names and fallbacks passed.");
}
