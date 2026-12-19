#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

namespace FnvTES {
// One 33 x 33 field covers the four 17 x 17 blocks: border vertices are
// shared. Keep absolute heights here; the geometry path can recenter later.
struct LandHeights
{
    static constexpr unsigned Side = 33;
    static constexpr unsigned Count = Side * Side;
    static constexpr unsigned PayloadBytes = 4 + Count + 3;
    float values[Count];
    float low, high;

    // PC 00534ad0 / 00535d00: each new row is relative to the first
    // vertex of the previous row, not the last. Only the base is swapped.
    bool Decode(const unsigned char* bytes, unsigned length, bool bigEndian)
    {
        if (!bytes || length != PayloadBytes)
            return false;
        unsigned char raw[4];
        for (unsigned i = 0; i != 4; ++i)
            raw[i] = bytes[bigEndian ? 3 - i : i];
        float row;
        std::memcpy(&row, raw, sizeof row);
        for (unsigned y = 0; y < Side; ++y)
        {
            float z = row;
            for (unsigned x = 0; x < Side; ++x)
            {
                const auto index = y * Side + x;
                const int delta = bytes[4 + index];
                z += static_cast<float>(delta < 128 ? delta : delta - 256);
                if (!(z >= -268435456.0f && z < 268435456.0f))
                    return false;
                if (x == 0)
                    row = z;
                const float value = static_cast<float>(static_cast<int>(z) * 8);
                values[index] = value;
                if (!index || value < low)
                    low = value;
                if (!index || value > high)
                    high = value;
            }
        }
        return true;
    }

    // PC 0053b550 / 0053f1e0: opposite diagonals in adjacent 128-unit
    // squares. On an exact grid edge use the preceding square, including
    // the final east and north edge of the cell.
    bool Sample(float x, float y, float& result) const
    {
        if (!(x >= 0 && x <= 4096 && y >= 0 && y <= 4096))
            return false;
        const auto column = Square(x);
        const auto line = Square(y);
        const float u = x / 128.0f - static_cast<float>(column);
        const float v = y / 128.0f - static_cast<float>(line);
        const auto* sw = values + line * Side + column;
        const float a = sw[0], b = sw[1], c = sw[Side], d = sw[Side + 1];
        if ((column + line) % 2 == 0)
            result = u > v ? a + u * (b - a) + v * (d - b)
                           : a + v * (c - a) + u * (d - c);
        else
            result = u + v > 1.0f ? d - ((1 - u) * (d - c) + (1 - v) * (d - b))
                                   : a + u * (b - a) + v * (c - a);
        return true;
    }

    // Call only with a finite coordinate in [0, 4096].
    static unsigned Square(float coordinate)
    {
        const auto index = static_cast<unsigned>(coordinate / 128.0f);
        return index && coordinate == static_cast<float>(index * 128) ? index - 1 : index;
    }
};
} // namespace FnvTES
