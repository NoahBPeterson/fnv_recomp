// gamebryo2.2/corelibs/nimain/nipoint3.cpp: NiColor, NiPoint3 (4 functions)

#include "NiStream.h"
#include "NiPoint3.h"
#include "NiColor.h"
#include "fnv_native_stream_bytes.h"
#include "fnv_native_viewer_strings.inl"

// PC 0x011f426c is one zero-initialized point. Keep it valid even for
// callers in another translation unit's static initialization.
const NiPoint3 NiPoint3::ZERO{};

// @fnv 0x00a59be0
void NiColor::LoadBinary(NiStream& stream)
{
    FnvStartup::ReadStreamValue(stream, r);
    FnvStartup::ReadStreamValue(stream, g);
    FnvStartup::ReadStreamValue(stream, b);
}

// @fnv 0x00a69780
void NiColor::SaveBinary(NiStream& stream)
{
    FnvStartup::WriteStreamValue(stream, r);
    FnvStartup::WriteStreamValue(stream, g);
    FnvStartup::WriteStreamValue(stream, b);
}

// @fnv 0x00a59af0
char* NiPoint3::GetViewerString_00a59af0(const char* prefix)
{
    return FormatViewerText(prefix, 0x40, "%s = (%g,%g,%g)", x, y, z);
}

#include "NiPoint3Sqrt.h"
#include <cmath>
#include <new>

unsigned int* NiPoint3_ms_pSqrtTable = nullptr;

// @fnv 0x00a59b50
unsigned int* __cdecl BuildSqrtLut()
{
    auto* table = static_cast<unsigned*>(_NiMalloc_00aa1070(256 * sizeof(unsigned)));
    if (!table)
        throw std::bad_alloc();
    // The two 128-entry halves sample [1, 2) and [2, 4) respectively.
    // Only the mantissa of each single-precision result is stored.
    for (unsigned i = 0; i < 256; ++i)
    {
        unsigned bits = (0x3f80u + i) << 16;
        float sample;
        std::memcpy(&sample, &bits, sizeof(sample));
        const float root = std::sqrt(sample);
        std::memcpy(&bits, &root, sizeof(bits));
        table[i] = bits & 0x7fffff;
    }
    return table;
}

// @fnv 0x00a7e930
void NiPoint3::InitializePoint3()
{
    if (!NiPoint3_ms_pSqrtTable)
        NiPoint3_ms_pSqrtTable = BuildSqrtLut();
}

// @fnv 0x00a7e940
void NiPoint3::ShutdownPoint3()
{
    _NiFree_00aa10f0(NiPoint3_ms_pSqrtTable);
    NiPoint3_ms_pSqrtTable = nullptr;
}
