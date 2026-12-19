
// src/unmapped/nismartpointer_o2_variant.cpp - flag-variant unit created 2026-10-17 by flag_variants.py for src/unmapped/nismartpointer.cpp functions whose prologue its flags cannot
// produce (frameless code in an /Od unit). Declarations copied from that unit's skeleton; move the functions to their real unit once identified.

// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../include/BSShaderPassPool.h"

template <>
ShaderBlockPool<NiD3DPass>::Block::Block(unsigned n, Block* previous)
    : entries(n ? CreatePassArray(n) : nullptr), count(n), next(previous)
{
}

// @fnv 0x00e80420
// src: COMMUNITY 0x00e80420
// pdb: NiTPool<NiD3DPass,NiTNewInterface<NiD3DPass> >::CreateNewObjects | NiD3DPass.obj | retail, object-file run extension, low
// pdb note: debug build links it to NiD3DPass::ShutdownPools
// pdb params: uiSize
// pdb locals: pkNewContainer, i
void NiD3DPassPool::Grow(unsigned count)
{
    AddBlock(count);
}
