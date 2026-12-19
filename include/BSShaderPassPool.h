#pragma once

#include "NiD3DPass.h"
#include "BSShaderStagePool.h"

NiD3DPass* CreatePassArray(unsigned count);
template <> ShaderBlockPool<NiD3DPass>::Block::Block(unsigned, Block*);
template <> ShaderBlockPool<NiD3DPass>::Block::~Block();

struct NiD3DPassPool : ShaderBlockPool<NiD3DPass>
{
    void Grow(unsigned count);
    NiD3DPass* Get()
    {
        if (!available)
        {
            Grow(growth);
            growth *= 2;
        }
        return TakeAvailable();
    }
};

extern "C" NiD3DPassPool* DAT_0126f72c;
namespace fnv_00e80150 { void __cdecl NiD3DPass_InitializePools(); }
void __cdecl ClearSpawnedObject();

static_assert(sizeof(NiD3DPassPool) == 2 * sizeof(void*) + 16, "pass pool");
static_assert(sizeof(NiD3DPassPool::Block) == 3 * sizeof(void*), "pass block");
