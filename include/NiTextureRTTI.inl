#pragma once
#include "NiSourceCubeMap.h"
#include "NiSceneTypes.h"

// The game and the standalone Gamebryo library must compare the same
// descriptor addresses, even without a renderer or a texture loaded.
// PC 00fb57e0, 00fb5790 and 00fb57b0.
const NiRTTI NiTexture::ms_RTTI("NiTexture", &FnvStartup::NiObjectNETRTTI);
const NiRTTI NiSourceTexture::ms_RTTI("NiSourceTexture", &NiTexture::ms_RTTI);
const NiRTTI NiSourceCubeMap::ms_RTTI("NiSourceCubeMap", &NiSourceTexture::ms_RTTI);
