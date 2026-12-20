#pragma once

#include "NiObject.h"
#include "NiTMap.h"
#include "MagicTarget.h"

#include "BSShaderProperty.h"

class NiBound;
class NiCamera;

namespace BSBatchPass
{
using RenderPass = BSShaderProperty::ShaderPassEntry;
}

class BSBatchRenderer__GeometryGroup;
class BSInstanceRendering;
void __cdecl BSBatchRenderer_EndPass();
class NiTListItem_BSBatchRenderer__GeometryGroup___;

class NiTPointerList_BSBatchRenderer__GeometryGroup___
{
public:
    __declspec(noinline) NiTPointerList_BSBatchRenderer__GeometryGroup___()
    {
        m_kItemCount.m_uiCount = 0;
        m_pkHead = 0;
        m_pkTail = 0;
    }

    __declspec(noinline) ~NiTPointerList_BSBatchRenderer__GeometryGroup___()
    {
        FUN_00b71300();
    }
    void FUN_00b71300();

    NiTListItem_BSBatchRenderer__GeometryGroup___* m_pkHead;
    NiTListItem_BSBatchRenderer__GeometryGroup___* m_pkTail;
    struct ItemCount
    {
        unsigned int m_uiCount;
    } m_kItemCount;
};

// pdb: class BSBatchRenderer, size 0x98, bases: NiObject, 13 members
class BSBatchRenderer : public NiObject
{
public:
    struct PassTextureSlots
    {
        void ClearPassTextureSlots();
    };

    void* pRenderPassA;
    NiTMap<unsigned int, unsigned int> RenderPassMap;
    unsigned int uiRenderPassCount;
    unsigned int uiCurrentFirstPass;
    unsigned int uiCurrentLastPass;
    BSInstanceRendering* pInstanceRenderer;
    BSSimpleList<unsigned short> kActivePassIndexList;
    int iGroupingAlphas;
    bool bAlphaGroupZPrePass;
    unsigned char _pad39[3];
    BSBatchRenderer__GeometryGroup* pGeometryGroupsA[13];
    BSBatchRenderer__GeometryGroup* pAlphaGroupA[2];
    NiTPointerList_BSBatchRenderer__GeometryGroup___ AlphaGroupList[2];
    BSBatchRenderer__GeometryGroup* pCurrentAlphaGroup[2];

    BSBatchRenderer(unsigned int, int);
    virtual ~BSBatchRenderer();
    // PC vtable +0x8c and +0x90, after NiObject.
    virtual void AddPassToGroup(BSBatchPass::RenderPass* pass, unsigned int passOverride);
    virtual void RenderBatches(unsigned int firstPass, unsigned int lastPass, bool alphaPass);

    bool FindBucketIndex(unsigned int, int&);
    bool FindPassBucket(unsigned int&, int&, bool&);
    bool FindOrCreateGroupBucket(unsigned int&, int&);
    void AddSortedGroup(const NiBound& bound, bool zPrepass, const NiCamera* camera, bool closest);
    void ReleaseGeometryGroups();
    void ClearAlphaLists(unsigned side);
    void FUN_00b99730();
    void ClearAllGroups(int);
    float ComputeAlphaDepth(unsigned side, const NiCamera* camera, bool closest) const;
    void UpdateVisibility(int idx, const NiCamera* camera, bool closest, float maxDist);
    void SortAlphaPasses(const NiCamera* camera, bool closest);
    bool HasListedItemInRange(unsigned int first, unsigned int last) const;
};
