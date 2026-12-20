#pragma once
#include "NiRTTI.h"

// Descriptors shared by scene traversal, shadow shaders and model loading.
// Tests are by object identity, not an RTTI name or an address in FalloutNV.exe.
namespace FnvStartup {
extern const NiRTTI NiObjectNETRTTI;
extern const NiRTTI NiAVObjectRTTI;
}

namespace NiSceneTypes {
extern const NiRTTI DynamicEffect;
extern const NiRTTI Light;
extern const NiRTTI DirectionalLight;
extern const NiRTTI PointLight;
extern const NiRTTI SpotLight;
extern const NiRTTI AmbientLight;
extern const NiRTTI SwitchNode;
}

extern NiRTTI DAT_011f36ac; // NiControllerManager
