#pragma once

class NiPoint3;

namespace TerrainLOD
{
    // 0057d0a0: both three-float inputs are passed by value.
    void TESTerrainLODManager_UpdateGrass(NiPoint3 position, NiPoint3 direction, float scale);
}
