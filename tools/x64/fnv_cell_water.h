#pragma once
#include <cfloat>

namespace FnvStartup {

// TESObjectCELL::GetWaterHeight (0x005471e0): the two extremes are
// different sentinels. Only +FLT_MAX asks for the world-space default.
inline float ExteriorWaterHeight(bool hasWater, bool interior, float stored, const float* worldDefault)
{
    if (!hasWater || interior)
        return -FLT_MAX;
    if (stored != FLT_MAX)
        return stored;
    return worldDefault ? *worldDefault : 0.0f;
}

// 0x00535b30: block zero is translated to the center of a 4096-unit
// exterior cell. Multiplication is also defined for negative grid cells.
inline float WaterOrigin(int grid)
{
    return static_cast<float>(grid) * 4096.0f + 2048.0f;
}

// 0x0049ef60: mesh coordinates are relative to the center, not the
// southwest corner. Preserve exact equality after world translation.
inline unsigned WaterEdgeMask(int gridX, int gridY, float x, float y)
{
    const float west = static_cast<float>(gridX) * 4096.0f;
    const float south = static_cast<float>(gridY) * 4096.0f;
    x += WaterOrigin(gridX);
    y += WaterOrigin(gridY);
    return (x == west ? 1u : x == west + 4096.0f ? 2u : 0u) |
           (y == south ? 8u : y == south + 4096.0f ? 4u : 0u);
}

// ExteriorCellLoader::LoadCellData (0x00528620). Mark the cell processed
// after generation; if it throws, leave it eligible for the next load.
template<class Generate>
void CheckExteriorWater(unsigned char& flags, unsigned char& processed, float minimum,
                        float waterHeight, bool autoWater, Generate generate)
{
    if (processed)
        return;
    constexpr unsigned char hasWater = 2;
    if (minimum < waterHeight)
        flags |= hasWater;
    else
        flags &= ~hasWater;
    if (autoWater && (flags & hasWater))
        generate();
    processed = 1;
}

} // namespace FnvStartup
