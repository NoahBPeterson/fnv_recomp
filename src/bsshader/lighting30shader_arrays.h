#pragma once

#include "../../include/NiPointer.h"

class NiD3DVertexShader;
class NiD3DPixelShader;

namespace Lighting30 {
// Both pixel tables own 50 handles. Only the first 24 alternate slots are
// populated by the loader, but all 50 participate in reset and recreation.
extern NiPointer<NiD3DPixelShader> pixelShaders[50];          // 0x01200c48
extern NiPointer<NiD3DPixelShader> alternatePixelShaders[50]; // 0x01200d10
extern NiPointer<NiD3DVertexShader> vertexShaders[57];        // 0x01200dd8
}
