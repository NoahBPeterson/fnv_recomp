#pragma once
#include "fnv_world_loading.h"

class GridCellArray;
class LoadedAreaBound;
class NiNode;
class Sky;
class TES;
class TESWaterSystem;

namespace FnvStartup {
// Main's scene construction owns these nodes; TES borrows them.
NiNode* ObjectLodRoot() noexcept;
NiNode* LandLodRoot() noexcept;
NiNode* WaterLodRoot() noexcept;
void ResetMainLodRoots() noexcept;
void InitializeWorldSky(Sky*);
void DestroyWorldSky(Sky*& worldSky);

bool CreateDataHandler(const char* directory);
void DestroyDataHandler();
GridCellArray* CreateWorldGrid();       // 0x004ba280

// Keep still-unported services as explicit native dependencies. In
// particular, never construct these into the old fixed-size byte shells.
void InstallWorldActivationCallback(); // 0x005764f0
void InstallWorldCollisionCallbacks(); // 0x00577450, 0x00577ca0
void CreateWorldSaveServices();         // 0x00856380, 0x00847480, 0x0084fc70
LoadedAreaBound* CreateLoadedAreaBound(float offset, float depth, float height, float damping);
TESWaterSystem* CreateWorldWater();     // 0x004e1650
void ShutdownWorld(TES&);               // 0x00450770
}
