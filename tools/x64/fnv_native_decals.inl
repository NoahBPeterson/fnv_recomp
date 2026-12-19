// Native PC lifetime of the manager, not the matching unit's second RNG.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiRefObject.h"
#include "NiCamera.h"
#include "NiRenderer.h"
#include "BSRenderedTexture.h"
#include "BSTempEffectSimpleDecal.h"
#include "BSShaderAccumulator.h"
#include "fnv_decal_manager.h"
#include "fnv_d3d9_query.h"
#include "fnv_render_cleanup.h"

namespace {
BGSDecalManager* manager = nullptr;
NiPointer<NiRefObject> decalReference; // 0x011c58e0
}
int DAT_011c57e4 = 0, DAT_011c57e8 = 0, DAT_011c57ec = 0;
unsigned DAT_011c57f0 = 0, DAT_011c57f4 = 0;
void DecalCaster_ClearInstance();

// 0x0049fcd0 / 0x0049fe20
BGSDecalManager::BGSDecalManager()
    : m_spShaderAccumulator(new BSShaderAccumulator(BSShaderManager::BRCM_NORMAL, 1, 759)),
      m_pDecalCamera(new NiCamera)
{
}
BGSDecalManager::~BGSDecalManager()
{
    DecalCaster_ClearInstance();
    decalReference = nullptr;
    m_kSimpleDecalList.clear();
    BGSDecalEmitterList.clear();
    m_spShaderAccumulator = nullptr;
    m_pDecalCamera = nullptr;
}

BGSDecalManager* BGSDecalManager::GetInstance()
{
    if (!manager)
        manager = new BGSDecalManager;
    return manager;
}

void DecalManager_Destroy_()
{
    delete manager;
    manager = nullptr;
}

// 0x004a4340: flush and destroy the pending query, not the decal.
void BGSDecalManager::ClearPendingQueries()
{
    if (m_kSimpleDecalList.empty())
        return;
    auto* renderer = NiRenderer::ms_pRenderer;
    if (renderer)
        renderer->NiXenonRenderer_LockRenderer();
    for (auto& entry : m_kSimpleDecalList)
        if (entry.m_pObject)
            FnvStartup::DiscardQuery(entry.m_pObject->pOcclusionQuery);
    if (renderer)
        renderer->NiXenonRenderer_UnlockRenderer();
}

void FnvStartup::ClearDecalQueries()
{
    BGSDecalManager::GetInstance()->ClearPendingQueries();
}

void FnvStartup::UpdateDecals()
{
    BGSDecalManager_UpdateDecals(BGSDecalManager::GetInstance());
}

void BGSDecalManager::UpdateDecalEmitters()
{
    for (auto it = BGSDecalEmitterList.begin(); it != BGSDecalEmitterList.end();)
    {
        auto previous = it++;
        if (auto* emitter = *previous)
        {
            emitter->BGSDecalEmitter_Update();
            if (emitter->finished)
            {
                BGSDecalEmitterList.erase(previous);
                delete emitter;
            }
        }
    }
}

void BGSDecalManager_RemoveAllDecals()
{
    DAT_011c57e4 = DAT_011c57e8 = DAT_011c57ec = DAT_011c57f0 = 0;
    auto* decals = BGSDecalManager::GetInstance();
    decals->m_kSimpleDecalList.clear();
    for (auto* emitter : decals->BGSDecalEmitterList)
        delete emitter;
    decals->BGSDecalEmitterList.clear();
}
