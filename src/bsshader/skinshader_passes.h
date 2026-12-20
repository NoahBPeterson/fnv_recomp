#pragma once

#include "../../include/NiD3DPass.h"

namespace SkinShaderPasses
{
    // PC 0x012022c0..0x01202324, inclusive. 0x01202328 is unrelated RTTI.
    constexpr unsigned Count = 26;
    extern NiPointer<NiD3DPass> passes[Count];
}
