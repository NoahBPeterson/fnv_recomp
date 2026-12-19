#pragma once

#include "fnv_tes_metadata.h"

namespace FnvTES {
namespace ReferenceRecord {
constexpr unsigned TransformBytes = 24;

inline bool DecodeTransform(const unsigned char* bytes, unsigned length, bool bigEndian,
                            float (&location)[3], float (&rotation)[3])
{
    if (length != TransformBytes)
        return false;
    for (unsigned i = 0; i != 3; ++i)
    {
        const auto pos = static_cast<std::uint32_t>(ReadInteger(bytes + 4 * i, 4, bigEndian));
        const auto angle = static_cast<std::uint32_t>(ReadInteger(bytes + 12 + 4 * i, 4, bigEndian));
        std::memcpy(&location[i], &pos, sizeof pos);
        std::memcpy(&rotation[i], &angle, sizeof angle);
    }
    return true;
}
}
}
