
// src/bsmenu/tile_o2_variant.cpp - flag-variant unit created 2026-10-17 by flag_variants.py for src/bsmenu/tile.cpp functions whose prologue its flags cannot
// produce (frameless code in an /Od unit). Declarations copied from that unit's skeleton; move the functions to their real unit once identified.

#include "Tile__FloatAction.h"

struct FUN_00bb79d0_class
{
    void __thiscall TileShaderProperty_SetUseScissorTest(bool value);
};

// @fnv 0x00bb79d0
// src: COMMUNITY 0x00bb79d0
void __thiscall FUN_00bb79d0_class::TileShaderProperty_SetUseScissorTest(bool value)
{
    *(char*)((char*)this + 0xac) = value;
}
