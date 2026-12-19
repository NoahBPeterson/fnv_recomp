
// src/gamebryo2.2/corelibs/nimain/nigeometrydata_od_variant.cpp - flag-variant unit created 2026-10-17 by flag_variants.py for src/gamebryo2.2/corelibs/nimain/nigeometrydata.cpp functions whose prologue its flags cannot
// produce (ebp frame in an /O2 unit). Declarations copied from that unit's skeleton; move the functions to their real unit once identified.

#include "nigeometrydata_decls.h"
#include "NiPoint3Sqrt.h"
#pragma optimize("", off)
#pragma optimize("", on)

// @fnv 0x00525340
// src: XBOX_PDB 0x00525340
// pdb: NiPoint3::UnitizeVector | TESObjectWEAP.obj | debug, upstream name already matches, high
// pdb params: v
// pdb locals: V
void NiPoint3_UnitizeVector(float* v)
{
    const float scale = NiPoint3Sqrt::InverseLength(v[0], v[1], v[2]);
    v[0] *= scale;
    v[1] *= scale;
    v[2] *= scale;
}
