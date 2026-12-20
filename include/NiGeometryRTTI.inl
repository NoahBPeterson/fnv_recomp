#pragma once

#include "NiGeometryRTTI.h"
#include "NiSceneTypes.h"

// NiGeometry owns these descriptors in both the game and the scene archive.
// PC initializers 00fb5d50, 00fb5bb0, 00fb6570, 00fb5ff0, 00fb5b90,
// 00fb5b10, 00fbaef0, 00fbaed0.
namespace NiGeometryTypes
{
const NiRTTI NiGeometry("NiGeometry", &FnvStartup::NiAVObjectRTTI); // 011f4acc
const NiRTTI NiLines("NiLines", &NiGeometry);                       // 011f4a48
const NiRTTI NiParticles("NiParticles", &NiGeometry);               // 011f5f64
const NiRTTI NiTriBasedGeom("NiTriBasedGeom", &NiGeometry);         // 011f5b70
const NiRTTI NiTriShape("NiTriShape", &NiTriBasedGeom);             // 011f4a40
const NiRTTI NiTriStrips("NiTriStrips", &NiTriBasedGeom);           // 011f4a20
const NiRTTI TallGrassTriShape("TallGrassTriShape", &NiTriShape);   // 012024c0
const NiRTTI TallGrassTriStrips("TallGrassTriStrips", &NiTriStrips);// 012024b8
}
