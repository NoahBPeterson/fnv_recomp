#include <climits>
#include <memory>
#include <stdexcept>
#include "BSTempNodeManager.h"
#include "TESWorldInstance.h"
#include "BSFadeMultipliers.h"
#include "GridCellArray.h"
#include "LoadedAreaBound.h"
#include "NiDirectionalLight.h"
#include "Sun.h"
#include "Atmosphere.h"
#include "fnv_startup_world.h"
#include "fnv_setting_globals.h"

void bhkWorld_SetUpdateType(int);
void bhkWorld_SetAddBipedWhenKeyframed(unsigned char);
void MessageHandler_SetWarningQueueing(unsigned char);
void General_bCheckPurgedTextureList_Set(unsigned char);
using WorldVisibilityCallback = void(*)(void*, bool);
void BSRangeNode_SetVisibilityChangedCB(WorldVisibilityCallback);
void TES_RangedNodeVisibilityChangedCB(TESObjectREFR*, bool);
void ExteriorCellLoader_Release();

TES* g_TES = nullptr;

// 0x00450d80. The six writes belong to TES, not the calendar object.
void TES::ResetCachedValues()
{
    iCurrentGridX = iCurrentGridY = INT_MAX;
    iCurrentQueuedX = iCurrentQueuedY = INT_MAX;
    iSaveGridX = iSaveGridY = INT_MAX;
}

// 0x0044fb20. No byte-clear of live subobjects or vtables. The only
// arrays allocated here are buffers of TESObjectCELL pointers.
TES::TES(const char* directory, NiNode* root, NiNode* land, Sky* sky, NiNode* water)
    : pGridDistantA(nullptr), pGridCellA(nullptr),
      pObjRoot(nullptr), pObjLandRoot(nullptr), pObjLODWaterRoot(nullptr),
      pTempNodeManager(nullptr), pObjLight(nullptr), pObjFog(nullptr),
      iCurrentGridX(INT_MAX), iCurrentGridY(INT_MAX),
      iCurrentQueuedX(INT_MAX), iCurrentQueuedY(INT_MAX),
      pInteriorCell(nullptr), pInteriorBuffer(nullptr), pExteriorBuffer(nullptr),
      iTempInteriorBufferSize(0), iTempExteriorBufferSize(0),
      iSaveGridX(INT_MAX), iSaveGridY(INT_MAX),
      bCollisionBoxes(false), bRunningCellTests(false), bRunningCellTests2(false),
      bRunningSubmergedObjectTest(false), pfnTACCallbackFunc(nullptr),
      pTACCallbackData(nullptr), pTACRegionFilter(nullptr), bShowLANDborders(false),
      pWaterSystem(nullptr), pSky(nullptr), iTotalToLoad(0), iLoaded(0),
      bDisablePercentageUpdate(false), bUpdateGridString(false),
      fCell_delta_x(0), fCell_delta_y(0), pWorldSpace(nullptr),
      spPreloadedAddonNodes(nullptr), BloodDecalPreload1(nullptr), spPreloadedForms(nullptr),
      pParticleCacheHead(nullptr), bFadeWhenLoading(true), bAllowUnusedPurge(true),
      iPlaceableWaterCount(0), pNavMeshInfoMap(nullptr), spLoadedAreaBound(nullptr)
{
    AutoMemContext context(10, true, __FILE__, __LINE__);
    NiObjectNET_SetCopyType(1);
    HavokSystem_Init();
    bhkWorld_SetUpdateType(*g_011c3c30.Int());
    FnvStartup::InstallWorldActivationCallback();
    bhkWorld_SetAddBipedWhenKeyframed(g_011c3da0.GetBoolValue());
    ApplyWorldDebrisSettings();
    bhkWorld_SetChaseDeltaMult(*g_011c3d28.Float());
    bhkWorld_SetMaxPickTimeNormal(*g_011c3e54.Float());
    bhkWorld_SetMaxPickTimeVATS(*g_011c3e94.Float());
    bhkWorld_SetEntityBatchRemoveRate(*g_011c3c3c.Int());
    bhkCharacterListener_SetMoveLimitMass(*g_011c3d4c.Float());
    ApplyWorldControllerSettings();
    TES_InitFadeOutMultipliers();
    SetFloatAt(_LODMultType::DISTANT_LOD, 0.0f);
    SetFloatAt(_LODMultType::ACTOR_BODY_PART, -1.0f);
    BSFadeNode_SetFadeOutThreshold(*g_011c3e18.Float());
    BSFadeNode_SetFadeInThreshold(*g_011c3d00.Float());
    BSFadeNode_SetFadeInTime(*g_011c3df4.Float());
    BSFadeNode_SetFadeOutTime(*g_011c3c5c.Float());
    BSFadeNode_SetDistanceMultiplier(*g_011c3d60.Float());
    MessageHandler_SetWarningQueueing(g_011c3e64.GetBoolValue());
    General_bCheckPurgedTextureList_Set(g_011c3ccc.GetBoolValue());
    FnvStartup::InstallWorldCollisionCallbacks();

    std::unique_ptr<GridCellArray> grid(FnvStartup::CreateWorldGrid());
    pGridCellA = grid.get();
    {
        AutoMemContext loading(0x12, true, __FILE__, __LINE__);
        FnvStartup::StartWorldLoadingServices(*g_011c3ea4.Int() > 1);
    }
    bool haveHandler = false;
    try
    {
        ExteriorCellLoader_Initialize();
        haveHandler = FnvStartup::CreateDataHandler(directory);
        if (!haveHandler)
            throw std::runtime_error("TES could not initialize its plugin list");
        FnvStartup::CreateWorldSaveServices();
        const auto grids = static_cast<uint64_t>(g_011c63cc.GetUInt());
        if (grids >= 65535)
            throw std::length_error("TES grid size exceeds its cell count type");
        const auto minExterior = grids * grids + grids * 2 + 1;
        if (minExterior > UINT_MAX)
            throw std::length_error("TES exterior buffer exceeds its count type");
        if (g_011c3c90.GetUInt() < minExterior)
            g_011c3c90.uValue.u = static_cast<unsigned>(minExterior);
        if (g_011c3e38.GetUInt() < 1)
            g_011c3e38.uValue.u = 1;
        auto interior = std::make_unique<TESObjectCELL*[]>(g_011c3e38.GetUInt());
        auto exterior = std::make_unique<TESObjectCELL*[]>(g_011c3c90.GetUInt());
        auto tempManager = std::make_unique<BSTempNodeManager>();

        // 0x004505a0 and 0x00450570 follow pointers out of Sun/Atmosphere.
        pSky = sky;
        pObjLight = sky && sky->pSun ? dynamic_cast<NiDirectionalLight*>(static_cast<Sun*>(sky->pSun)->spLight.m_pObject) : nullptr;
        pObjFog = sky && sky->pAtmosphere ? static_cast<Atmosphere*>(sky->pAtmosphere)->spFog.m_pObject : nullptr;
        pObjRoot = root;
        pObjLandRoot = land;
        pObjLODWaterRoot = water;
        pTempNodeManager = tempManager.get();
        spLoadedAreaBound = FnvStartup::CreateLoadedAreaBound(20.0f, 600.0f, 1000.0f, 0.3f);
        if (root)
            root->AttachChildInAvailableSlot(static_cast<NiAVObject*>(tempManager.get()), true);
        TrackWorldGridArea(static_cast<unsigned>(grids));
        BSRangeNode_SetVisibilityChangedCB([](void* object, bool visible) {
            TES_RangedNodeVisibilityChangedCB(static_cast<TESObjectREFR*>(object), visible);
        });
        pInteriorBuffer = interior.release();
        pExteriorBuffer = exterior.release();
        tempManager.release();
        grid.release();
    }
    catch (...)
    {
        ExteriorCellLoader_Release();
        FnvStartup::StopWorldLoadingServices();
        if (haveHandler)
            FnvStartup::DestroyDataHandler();
        throw;
    }
}
