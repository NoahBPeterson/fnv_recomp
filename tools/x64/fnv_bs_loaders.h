#pragma once

// Keep this boundary independent of the C++ standard library. The matching
// units have local allocation declarations that predate the modern CRT.
class NiObject;

namespace FnvNif {
NiObject* CreateBoundData();
NiObject* CreatePlacementData();
NiObject* CreateFurnitureData();
NiObject* CreateWeightData();
void RegisterBSReferences();
void RegisterBSExtraData();
}
