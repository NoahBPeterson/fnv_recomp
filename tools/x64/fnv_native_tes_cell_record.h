#pragma once

#include "fnv_tes_metadata.h"

namespace FnvTES {
namespace CellRecord {
constexpr unsigned ExteriorBytes = 12;
constexpr unsigned LightingBytes = 40;
constexpr unsigned LightingStorageBytes = LightingBytes + 4;

inline bool DecodeFlags(const unsigned char* bytes, unsigned size, bool bigEndian, unsigned char& flags)
{
    if (size != 1 && size != 4)
        return false;
    flags = static_cast<unsigned char>(ReadInteger(bytes, size, bigEndian));
    return true;
}

inline bool DecodeExterior(const unsigned char* bytes, unsigned size, bool bigEndian,
                           int& x, int& y, unsigned& flags)
{
    if (size != 8 && size != ExteriorBytes)
        return false;
    x = static_cast<std::int32_t>(ReadInteger(bytes, 4, bigEndian));
    y = static_cast<std::int32_t>(ReadInteger(bytes + 4, 4, bigEndian));
    // The retail converter at 0x00462230 swaps only the two coordinates.
    flags = size == ExteriorBytes ? static_cast<unsigned>(ReadInteger(bytes + 8, 4, false)) : 0;
    return true;
}

inline bool DecodeLighting(const unsigned char* bytes, unsigned size, bool bigEndian, void* lightingStorage)
{
    if (size > LightingStorageBytes || size % 4)
        return false;
    auto* output = static_cast<unsigned char*>(lightingStorage);
    for (unsigned offset = 0; offset < size; offset += 4)
    {
        // 0x00526790 handles only the 10 lighting fields. Keep the runtime
        // record offset untouched if the file omits the trailing word.
        const auto word = static_cast<std::uint32_t>(ReadInteger(bytes + offset, 4, bigEndian && offset < LightingBytes));
        std::memcpy(output + offset, &word, sizeof word);
    }
    return true;
}
}
}
