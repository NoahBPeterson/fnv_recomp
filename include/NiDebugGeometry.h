#pragma once
#include "NiTriShape.h"
#include "NiColorA.h"

// 0x004B29B0: the optional no-lighting property belongs to the returned shape.
NiTriShape* __cdecl CreateOctahedron(float size, const NiColorA* color, bool lighting);
