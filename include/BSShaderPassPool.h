#pragma once

#include "NiD3DPass.h"
#include "BSShaderStagePool.h"

// A texture stage has its own non-atomic reference count and return pool.
// Keep the temporary used by SetStage alive even when the array grows.
template <> inline NiPointer<BeamStage>::NiPointer(BeamStage* stage) : m_pObject(stage)
{
    if (stage)
        stage->IncRefCount();
}
template <> inline NiPointer<BeamStage>::~NiPointer()
{
    if (m_pObject)
        m_pObject->DecRefCount();
}

using PassStageArray = NiTArray<NiPointer<BeamStage>, NiTNewInterface<NiPointer<BeamStage>>>;
template <> void PassStageArray::SetSize(unsigned int capacity);
template <> void PassStageArray::SetAt(unsigned int index, const NiPointer<BeamStage>& value);

// ShadowLightShader still declares the rest of the pass locally. Both paths
// own the same NiTObjectArray; no cast between the two pass types is needed.
struct StageSet
{
    void* m_vtbl;
    char m_szName[16];
    unsigned int m_uiCurrentStage;
    unsigned int m_uiStageCount;
    unsigned int m_uiTexturesPerPass;
    NiTObjectArray<NiPointer<BeamStage>> m_kStages;

    int NiD3DPass_SetStage(unsigned int index, StageReturn* stage);
};

static_assert(sizeof(NiPointer<BeamStage>) == sizeof(void*), "Pass stage stride");
static_assert(offsetof(StageSet, m_kStages) == offsetof(NiD3DPass, m_kStages), "Pass stage array");
static_assert(sizeof(StageSet) == offsetof(NiD3DPass, m_pkRenderStateGroup), "Pass prefix");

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
