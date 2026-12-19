#pragma once
#include <stddef.h>

namespace FnvSky {
// The typed TESFile reader checks the scalar size and performs byte swapping.
// Commit only a count that will fit every fixed-size cloud array.
template<class File, class Texture, size_t N>
bool ReadLayerCount(File& file, int& layers, const Texture (&)[N])
{
    int value;
    if (!file.GetChunkData(&value) || value < 0 || static_cast<size_t>(value) > N)
        return false;
    layers = value;
    return true;
}

// PC 0x010231e8 stores the single-precision 1/255 promoted to a double.
inline float WeatherValue(unsigned char value, float maximum, float minimum)
{
    constexpr double scale = 1.0f / 255.0f;
    return static_cast<float>(value * scale * (maximum - minimum) + minimum);
}

inline unsigned char CloudSpeed(const unsigned char (&speeds)[4], int layers, int index)
{
    if (layers <= 0)
        return 0x33;
    return speeds[index >= 0 && index < layers && index < 4 ? index : 0];
}
}
