#pragma once

#include "BSRenderStateGroup.h"
#include "BSShaderStagePool.h"

using RenderStateEntry = D3DRenderStateGroup::NiD3DRenderStateEntry;

// The group array has nontrivial destructors; the entry array does not.
// Keep their allocators and compiler-generated array cookies paired.
D3DRenderStateGroup* CreateRenderStateGroups(unsigned count);
void DeleteRenderStateGroups(D3DRenderStateGroup* groups);
template <> ShaderBlockPool<D3DRenderStateGroup>::Block::Block(unsigned, Block*);
template <> ShaderBlockPool<D3DRenderStateGroup>::Block::~Block();
template <> ShaderBlockPool<RenderStateEntry>::Block::Block(unsigned, Block*);
template <> ShaderBlockPool<RenderStateEntry>::Block::~Block();

struct RenderStateGroupPool : ShaderBlockPool<D3DRenderStateGroup>
{
    void Grow(unsigned count);
};

struct RenderStateEntryPool : ShaderBlockPool<RenderStateEntry>
{
    RenderStateEntryPool() { initialGrowth = growth = 16; }
    void Grow(unsigned count);
};

extern RenderStateGroupPool* DAT_0126f718;
extern RenderStateEntryPool* DAT_0126f71c;

static_assert(sizeof(RenderStateGroupPool) == 2 * sizeof(void*) + 16, "render-state group pool");
static_assert(sizeof(RenderStateEntryPool) == sizeof(RenderStateGroupPool), "render-state entry pool");
static_assert(sizeof(RenderStateGroupPool::Block) == 3 * sizeof(void*), "render-state group block");
static_assert(sizeof(RenderStateEntryPool::Block) == sizeof(RenderStateGroupPool::Block), "render-state entry block");
