
// src/gamebryo2.2/corelibs/nimain/nigeometrydata_od_variant.cpp - flag-variant unit created 2026-10-17 by flag_variants.py for src/gamebryo2.2/corelibs/nimain/nigeometrydata.cpp functions whose prologue its flags cannot
// produce (ebp frame in an /O2 unit). Declarations copied from that unit's skeleton; move the functions to their real unit once identified.

#include "NiPoint3.h"
#include "NiPoint3Sqrt.h"
#pragma optimize("", off)
#pragma optimize("", on)

// @fnv 0x00525340
// src: XBOX_PDB 0x00525340
// pdb: NiPoint3::UnitizeVector | TESObjectWEAP.obj | debug, upstream name already matches, high
// pdb params: v
// pdb locals: V
void NiPoint3::NiPoint3_UnitizeVector(NiPoint3& point)
{
    const float scale = NiPoint3Sqrt::InverseLength(point.x, point.y, point.z);
    point.x *= scale;
    point.y *= scale;
    point.z *= scale;
}
