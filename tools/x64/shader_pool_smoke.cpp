#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "fnv_x64.h"
#include <windows.h>
#include "BSShaderStagePool.h"
#include "NiFixedString.h"
#include "NiShaderConstantRelease.h"
#include "fnv_native_allocator.h"
#include <stdio.h>
#include <cassert>

char* NiGlobalStringTable::ms_pcEmptyString = nullptr;
struct TestKey { unsigned refs = 1, length = 1; char text[2]{}; };
static TestKey keys[4];
static unsigned order[4], observed;
unsigned constants = 0;
bool NiShaderFactory_ReleaseGlobalShaderConstant(const NiFixedString* key)
{
    if (!key->m_kHandle)
        ++constants;
    else
    {
        const unsigned index = *key->m_kHandle - 'a';
        assert(index < 4 && keys[index].text == key->m_kHandle && keys[index].refs == 2);
        assert(observed < 4 && DAT_0126f6cc->available == 0);
        order[observed++] = index;
    }
    return false;
}
StagePool *DAT_0126f6cc = nullptr;
StageStatePool *DAT_0126f9a0 = nullptr;
#include "stage_bodies.inl"

#define CHECK(x)                                                                                             \
    do                                                                                                       \
    {                                                                                                        \
        if (!(x))                                                                                            \
        {                                                                                                    \
            printf("FAIL %d %s\n", __LINE__, #x);                                                            \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)
int main()
{
    CHECK(FnvMemory::Initialize());
    CHECK(sizeof(StageReturn) == 104 && sizeof(StagePool) == 24 && sizeof(BeamTextureState) == 184);
    for (unsigned round = 0; round < 3; ++round)
    {
        NiD3DTextureStageGroup_InitializePools();
        CreateStagePool();
        StagePool &pool = *DAT_0126f6cc;
        StageStatePool &states = *DAT_0126f9a0;
        CHECK(!pool.available && !states.available);
        StageReturn *a[56] = {};
        for (unsigned i = 0; i < 56; ++i)
        {
            AssignStageFromPool(a[i]);
            auto t = a[i];
            CHECK(t && t->m_bPooled && t->m_bEnableState && t->m_uiRefCount == 1);
            CHECK(t->m_pTextureState && t->m_pTextureState->pooled);
            CHECK(i < 8    ? pool.available == 7 - i
                  : i < 24 ? pool.available == 23 - i
                           : pool.available == 55 - i);
            for (unsigned j = 0; j < i; ++j)
                CHECK(t != a[j] && t->m_pTextureState != a[j]->m_pTextureState);
            t->m_uiStage = i;
        }
        CHECK(pool.blocks->count == 32 && pool.blocks->next->count == 16 &&
              pool.blocks->next->next->count == 8);
        CHECK(!pool.available && !states.available && pool.growth == 64 && states.growth == 64);
        auto stage = a[9];
        auto settings = stage->m_pTextureState;
        BeamStageConstantRef ref{};
        stage->m_pConstant = &ref;
        stage->m_pkTexture = a[2];
        settings->current.enabled[5] = true;
        settings->savedSamplers.enabled[4] = true;
        settings->flagged[4] = true;
        settings->flaggedCount = 1;
        if (round == 1)
        {
            BeamStage *passSlot = stage;
            CHECK(--passSlot->m_uiRefCount == 0);
            passSlot->ReturnToPool();
        }
        else
            stage->DecRefCount();
        CHECK(pool.available == 1 && states.available == 0 && constants == round + 1);
        pool.Put(stage);
        CHECK(pool.available == 1);
        a[9] = nullptr;
        AssignStageFromPool(a[9]);
        CHECK(a[9] == stage && stage->m_pTextureState == settings && !stage->m_pConstant &&
              !stage->m_pkTexture);
        CHECK(!settings->current.enabled[5] && !settings->savedSamplers.enabled[4] && !settings->flagged[4] &&
              !settings->flaggedCount);
        for (unsigned i = 0; i < 56; ++i)
        {
            CHECK(a[i]->m_uiStage == (i == 9 ? 0 : i));
            a[i]->DecRefCount();
        }
        CHECK(pool.available == 56 && states.available == 0);
        a[0] = nullptr;
        AssignStageFromPool(a[0]);
        AssignStageFromPool(a[0]);
        CHECK(pool.available == 55 && a[0]->m_uiRefCount == 1);
        a[0]->DecRefCount();
        // Check reverse entry order within the newest block, then older blocks.
        observed = 0;
        BeamStageConstantRef records[4]{};
        StageReturn* selected[] = {pool.blocks->entries, pool.blocks->entries + 31,
                                   pool.blocks->next->entries, pool.blocks->next->next->entries};
        for (unsigned i = 0; i < 4; ++i)
        {
            keys[i].text[0] = static_cast<char>('a' + i);
            records[i].keyHandle = keys[i].text;
            selected[i]->m_pConstant = &records[i];
        }
        DestroyStagePool();
        CHECK(observed == 4 && order[0] == 1 && order[1] == 0 && order[2] == 2 && order[3] == 3);
        for (const auto& key : keys)
            CHECK(key.refs == 1);
        CHECK(!DAT_0126f6cc && states.available == 56);
        StageReturn *standalone = new StageReturn;
        CHECK(!standalone->m_bPooled && states.available == 55);
        standalone->IncRefCount();
        standalone->DecRefCount();
        CHECK(states.available == 56);
        NiD3DTextureStageGroup_ShutdownPools();
        CHECK(!DAT_0126f9a0);
    }
    printf("PASS native x86 stage pool: 3 cycles; 8+16+32 stages and settings each, duplicate return, "
           "recycle, replace, pinned keys and reverse array shutdown.\n");
}
