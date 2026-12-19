#include "nitpool_decls.h"

template <>
ShaderBlockPool<D3DRenderStateGroup>::Block::Block(unsigned n, Block* previous)
    : entries(n ? CreateRenderStateGroups(n) : nullptr), count(n), next(previous)
{
}

// @fnv 0x00e7f160
void RenderStateGroupPool::Grow(unsigned count)
{
    AddBlock(count);
}
