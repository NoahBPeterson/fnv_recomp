#include "BSShaderLevels.inl"
// Recording endpoints for the pool test. The production Win32 manager asserts
// the complete accumulator layout; here only ownership and order are observed.
#include "BSShaderManager.h"
#include "NiPointer.h"
#include "shadow_accumulators.h"
#include <cassert>
#include <cstdio>
#include "fnv_x64.h"

int DAT_011f91d8;
static unsigned made, freed, lightFrees;
static unsigned releaseOrder[8];

struct ShadowSceneLight
{
    unsigned refs = 1;
    void IncRefCount() { ++refs; }
    void DecRefCount() { assert(refs); if (!--refs) ++lightFrees; }
};

class BSShaderAccumulator
{
public:
    unsigned m_uiRefCount = 0;
    unsigned id = made++;
    NiPointer<ShadowSceneLight> spShadowLight;
    BSShaderAccumulator(BSShaderManager::BATCHRENDERER_CREATION_MODE mode, unsigned n, unsigned passes)
    {
        assert(mode == BSShaderManager::BRCM_NORMAL && n == 1 && passes == 759);
    }
    void SetShadowLight(ShadowSceneLight* light);
    void DecRefCount()
    {
        assert(m_uiRefCount);
        if (!--m_uiRefCount)
        {
            releaseOrder[freed++] = id;
            delete this;
        }
    }
};

#include "shadow_slots.inl"

static void exercise(int inside, int outside)
{
    made = freed = lightFrees = 0;
    BSShaderManager_SetMaxShadowMaps(BSMAX_00647b70(outside, inside));
    CreateShadowAccumulators();
    BSShaderManager_ResetNextAvailableShadowMapAccumulator();
    assert(made == unsigned(inside > outside ? inside : outside));
    if (!made)
    {
        ReleaseShadowAccumulators();
        assert(!ShadowAccumulators::slots && !freed);
        return;
    }
    auto* first = BSShaderManager_GetNextAvailableShadowMapAccumulator();
    assert(first->id == 0 && first->m_uiRefCount == 1);
    for (unsigned i = 1; i < made; ++i)
    {
        auto* item = BSShaderManager_GetNextAvailableShadowMapAccumulator();
        assert(item->id == i && item->m_uiRefCount == 1);
    }
    BSShaderManager_ResetNextAvailableShadowMapAccumulator();
    assert(BSShaderManager_GetNextAvailableShadowMapAccumulator() == first);
    NiPointer<BSShaderAccumulator> held;
    held = first;
    held = first;
    assert(first->m_uiRefCount == 2);
    ShadowSceneLight a, b;
    first->SetShadowLight(&a);
    first->SetShadowLight(&a);
    assert(a.refs == 2);
    first->SetShadowLight(&b);
    assert(a.refs == 1 && b.refs == 2);
    a.DecRefCount();
    b.DecRefCount();
    assert(lightFrees == 1 && b.refs == 1);
    ReleaseShadowAccumulators();
    assert(!ShadowAccumulators::slots && freed + 1 == made);
    for (unsigned i = 0; i < freed; ++i)
        assert(releaseOrder[i] == i + 1);
    assert(first->m_uiRefCount == 1 && b.refs == 1);
    held = static_cast<BSShaderAccumulator*>(nullptr);
    assert(freed == made && releaseOrder[freed - 1] == 0 && lightFrees == 2);
}

int main()
{
    for (int level = 0; level <= 7; ++level)
    {
        BSShaderLevels::pixel = 7 - level;
        BSShaderLevels::renderer = level;
        DAT_011f91d8 = 0x6000002f;
        BSShaderManager_EnableShadows(true);
        assert(DAT_011f91d8 == 0x6000003f);
        assert(BSShaderManager_GetShadows() == (level >= 3));
        BSShaderManager_EnableShadows(false);
        assert(DAT_011f91d8 == 0x6000002f && !BSShaderManager_GetShadows());
    }
    exercise(4, 2);
    exercise(1, 7);
    exercise(1, 1);
    exercise(0, 0);
    std::puts("PASS Win32: 8 shader levels, 4 shadow pool sizes, cursor, borrowing, replacement and release.");
}
