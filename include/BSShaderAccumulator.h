#pragma once

#include <stddef.h>
#include "NiCriticalSection.h"
#include "NiAlphaAccumulator.h"
#include "NiAVObject.h"
#include "BSShaderManager.h"
#include "BSShaderProperty.h"
#include "BSBatchPassList.h"
#include "NiTPointerMap.h"
#include "NiColorA.h"

class BSBatchRenderer;
class NiNode;
extern NiPointer<NiNode> g_renderPassTree;
extern bool g_captureRenderPassTree;
class BSMultiBoundCapsule;
class BSInstanceRendering;
class BSRenderedTexture;
class ReferenceVolume;
class RenderQuery;
class ShadowSceneLight;
class ShadowSceneNode;

// pdb: class BSShaderAccumulator, size 0x280, bases: NiAlphaAccumulator, 43 members
class BSShaderAccumulator : public NiAlphaAccumulator
{
public:
    static const NiRTTI ms_kRTTI;
    const NiRTTI* GetRTTI() const override;
    static BSShaderAccumulator* FromAccumulator(NiAccumulator* accumulator);
    void StartGroupingAlphas(const NiBound& bound, bool zPrepass);
    void StopGroupingAlphas();
    void RenderAlphaGeometry(bool secondSide);
    void RenderTiles();
    void SetShaderPassEnabled(unsigned group, bool alphaPass);
    void RenderPassGroup(unsigned first, unsigned last, bool alphaPass, int group);
    void SortAlphaPasses();
    void FinishAccumulating() override;
    bool RegisterObject(NiGeometry* geometry) override;
    bool AddShared(NiAVObject* object) override;
    void ClearSharedMap() override;
    virtual void FinishAccumulatingPreResolveDepth();
    virtual void FinishAccumulatingPostResolveDepth();
    // Slot 44 of PC table 010adff8 is 00d070a0, a bare ret 8.
    virtual void ReservedPassHook(unsigned, unsigned) {}

    enum etAccumulationMode
    {
        BSSA_ACCUMNORMAL = 0,
        BSSA_ACCUMDEPTHMAP = 1,
        BSSA_ACCUMLOD = 2,
        BSSA_ACCUMNONE = 3
    };

    struct RenderQueryState
    {
        RenderQuery* m_pRenderQuery;
        bool m_bQueryPending;
        unsigned char unk05[3];
        float m_fQueryValue;
        unsigned int m_uiQueryFlags;
        unsigned int m_uiQueryResult;
    };

    ~BSShaderAccumulator() override;
    BSShaderAccumulator(const BSShaderAccumulator&) = delete;
    BSShaderAccumulator& operator=(const BSShaderAccumulator&) = delete;
    BSShaderAccumulator(BSShaderManager::BATCHRENDERER_CREATION_MODE eMode, unsigned int uiA, unsigned int uiB);
    // Uses the inherited NiMemObject allocator and size-aware deletion.
    void SetShadowLight(ShadowSceneLight* light);

    void ClearActivePasses();
    void ClearAllBoundVolumes();
    void RemoveBoundVolume(unsigned int referenceID);
    void AddAndUpdateBoundVolume(unsigned int referenceID, const NiBound& bound, bool runTest);
    bool CheckVolumeState(unsigned int referenceID, bool runQuery);
    void ClearAllQueries();
    void ClearSunQueries();
    void PollQuery(unsigned int index);
    void UpdateQueries();
    void RenderGeometryPass(NiGeometry* geometry, unsigned int index, NiCamera* camera);
    void SetupDepth(NiCamera* apWorldCamera, NiCamera* ap1stPersonCamera, BSRenderedTexture* apCurRenderTarget);
    void SetupDepthCameras(NiCamera* apWorldCamera, NiCamera* ap1stPersonCamera);
    void SetAccumulate(bool bAccumulate);
    void BSShaderAccumulator_SetShadowSceneNode(void*);
    void FUN_004a1040(unsigned int);
    void BSShaderAccumulator_SetWaterReflection(unsigned char abFlag);
    void BSShaderAccumulator_SetSilhouetteColor(const NiColorA* apData);
    void BSShaderAccumulator_SetRenderWaterDepth(bool);
    void BSShaderAccumulator_SetRenderDecals(bool);
    void MobileObject_SetSoundCallBackSuccess(bool);
    bool GetWaterRefractionPassWithinRange(unsigned first, unsigned last) const;
    void BSShaderAccumulator_RenderNormals(void* apCamera, BSRenderedTexture* apCurRenderTarget);

    etAccumulationMode eAccumulationMode; // src: XBOX_RETAIL_PDB +0x34 (old: _unverified_eAccumulationMode)
    bool bWorldGeometry;
    bool bCacheGeometry; // src: XBOX_RETAIL_PDB +0x39 (old: _unverified_bCacheGeometry)
    bool bDoDepthPasses;
    unsigned char _pad3B[1];
    unsigned int uiSunPixelCount;
    bool bWaitingForSunQueury;
    unsigned char _pad41[3];
    float fPercentSunOccludedStored;
    RenderQueryState pSunTests[3];
    bool bAccumulate;
    bool b1stPerson;
    bool bRenderNoShader;
    unsigned char _pad87[1];
    unsigned short usQueryCount;
    unsigned short usQuerySize;
    RenderQuery** ppOcclusionQuery;
    NiTPointerList<NiGeometry*> pVolumetricFogGeometry;
    BSBatchRenderer__PassList pRenderedGeometryCache[4];
    BSBatchRenderer__PassList pRendered1stPersonGeometryCache[4];
    NiPointer<NiGeometry> spBoundTestGeometry;
    NiTPointerList<ReferenceVolume*> ReferenceVolumeList;
    unsigned int uiLastOcclusionRef;
    bool bLastOcclusionResult;
    unsigned char _pad151[3];
    NiColorA kSilhouetteColor;
    bool bWaterReflection;
    bool bWaterRefraction;
    bool bCellHasWater;
    bool bUnderWater;
    int iCurrentWaterHeight;
    bool bRenderDecals;
    unsigned char _pad16D[3];
    BSInstanceRendering* pInstanceRenderer;
    BSBatchRenderer* pBatchRenderer[2];
    unsigned int* puicurrentPassA;
    int* picurrentBucketA;
    bool* pbcurrentFirstPassA;
    bool* pbcurrentActiveA;
    unsigned int uiBatchRendererCount;
    unsigned int uiBatchRendererPassCount;
    ShadowSceneNode* pActiveShadowSceneNode;
    NiPointer<BSRenderedTexture> spWaterFogRenderTarget;
    int eRenderMode;
    NiPointer<ShadowSceneLight> spShadowLight;
    BSShaderProperty::ShaderPassEntry kAlphaRenderPass;
    NiTPointerMap<NiAVObject*, bool> kRoomSharedMap;
    unsigned char _pad1C4[60];
    // PC uses an SDK critical section in this 128-byte storage, not the
    // NiCriticalSection owner/count bookkeeping.
    alignas(void*) unsigned char BSCPSharedCrit[128];
};

#if defined(_M_IX86)
static_assert(sizeof(BSShaderAccumulator) == 0x280, "PC accumulator");
static_assert(offsetof(BSShaderAccumulator, pSunTests) == 0x48, "PC sun tests");
static_assert(offsetof(BSShaderAccumulator, pRenderedGeometryCache) == 0x9c, "PC rendered cache");
static_assert(offsetof(BSShaderAccumulator, ReferenceVolumeList) == 0x140, "PC volume list");
static_assert(offsetof(BSShaderAccumulator, pBatchRenderer) == 0x174, "PC batch slots");
static_assert(offsetof(BSShaderAccumulator, eRenderMode) == 0x19c, "PC mode");
static_assert(offsetof(BSShaderAccumulator, kAlphaRenderPass) == 0x1a4, "PC alpha pass");
static_assert(offsetof(BSShaderAccumulator, kRoomSharedMap) == 0x1b4, "PC room map");
static_assert(offsetof(BSShaderAccumulator, BSCPSharedCrit) == 0x200, "PC room lock");
#endif
