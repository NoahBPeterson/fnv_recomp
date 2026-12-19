#pragma once

#include <cstdint>
#include <cstring>

namespace FnvTES {
namespace IdleRecord {
struct Links {
    std::uint32_t parent, previous;
};
static_assert(sizeof(Links) == 8, "ANAM contains two form IDs, never pointers");

inline bool DecodeLinks(const unsigned char* bytes, unsigned length, bool bigEndian, Links& links)
{
    if (length != sizeof(Links))
        return false;
    const auto word = [bigEndian](const unsigned char* p) {
        std::uint32_t value = 0;
        for (unsigned i = 0; i < 4; ++i)
            value = (value << 8) | p[bigEndian ? i : 3 - i];
        return value;
    };
    links = {word(bytes), word(bytes + 4)};
    return true;
}

// Earlier PC records end after the two-byte replay delay. Do not read
// the following record header as the optional flags and reserved byte.
template<class Data>
bool DecodeData(const unsigned char* bytes, unsigned length, bool bigEndian, Data& data)
{
    static_assert(sizeof(Data) == 8, "IDLE data block");
    if (length != 6 && length != 8)
        return false;
    data = {};
    std::memcpy(&data, bytes, length);
    if (bigEndian)
        data.m_usReplayDelay = static_cast<unsigned short>((bytes[4] << 8) | bytes[5]);
    return true;
}
}
}
