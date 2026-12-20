#pragma once

#include "NiTexture.h"

class NiFixedString;
class NiPixelFormat;

// PC 011A9598: default layout, alpha format and mip policy, in this order.
extern NiTexture::TextureFormatPreferences DAT_011a9598;
extern const NiPixelFormat DAT_011aa2e8;        // RGB24
extern const NiPixelFormat gNiPoint3StartupSrc; // RGBA32 (011AA2A0)

// Allocated together in BSShaderUtil::InitSDM and released at B6C130.
extern NiFixedString* DAT_011fa050;
extern NiFixedString* DAT_011fa054;
