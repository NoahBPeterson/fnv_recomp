#include <d3d9.h>
#include <float.h>
#include "../../include/BSShaderProperty.h"
#include "../../include/NiTListItem.h"
// bsshader/bsbatchrenderer.cpp: BSBatchRenderer and rendering helpers (43 functions)

// Keep generated support templates separate from the shared scene hierarchy.
#include "NiObject.h"
#include "../../include/NiTPointerAllocator_unsigned_int_.h"
#include "bsbatchrenderer_types_BSBatchRenderer.h"
#include "../../include/BSBatchRenderer.h"
#include "bsbatchrenderer_private.h"
#include "bsbatchrenderer_pass_list.inl"
#include "../../include/BSFadeNode.h"
#include "../../include/NiDefaultBound.h"
#include "../../include/NiCamera.h"
#include <memory>
#include "../../include/NiTPointerListBase.h"
#include "../../include/NiRenderer.h"
#include "../../include/NiDX9Renderer.h"
#include "../../include/BSShader.h"
#include "bsbatchrenderer_pass_state.h"
#include "../../include/BSShaderStage.h"
#include "bsbatchrenderer_render_state.h"
#include "../../include/NiGeometry.h"
#include "../../include/NiGeometryBound.inl"
#include "../../include/NiAlphaProperty.h"
#include "../../include/NiStencilProperty.h"
#include "../../include/BSShaderAccumulator.h"
#include "lighting30shader_lighting30_factory_types.h"

using BatchPassNode = NiTListItem<BSBatchPass::RenderPass*>;
#if !defined(_WIN64)
static_assert(sizeof(BSBatchPass::RenderPass) == 0x10, "PC pass");
static_assert(offsetof(BSBatchPass::RenderPass, m_usShaderPassType) == 4, "PC pass ID");
static_assert(offsetof(BSBatchPass::RenderPass, m_bIsBest) == 7, "PC pass sort flag");
static_assert(offsetof(BSBatchRenderer, RenderPassMap) == 0x0c, "PC pass map");
static_assert(offsetof(BSBatchRenderer, kActivePassIndexList) == 0x2c, "PC active IDs");
static_assert(offsetof(BSShaderAccumulator, bWaterReflection) == 0x164, "PC reflection");
static_assert(offsetof(BSShaderAccumulator, bWaterRefraction) == 0x165, "PC refraction");
static_assert(offsetof(BSShaderProperty, ulFlags) == 0x20, "PC shader flags");
static_assert(offsetof(BSShaderProperty, fAlpha) == 0x28, "PC shader alpha");
static_assert(offsetof(BSShaderProperty, fFadeAlpha) == 0x2c, "PC shader fade");
static_assert(offsetof(NiAlphaProperty, m_uFlags) == 0x18, "PC alpha flags");
static_assert(offsetof(NiStencilProperty, mode) == 0x18, "PC stencil flags");
#endif

template <> inline BSSimpleList<unsigned short>::BSSimpleList()
{
    m_item = 0;
    m_pkNext = 0;
}

template <> inline BSSimpleList<unsigned short>::~BSSimpleList()
{
    RemoveAll();
}

// @fnv 0x00b9a490
// pdb: BSBatchRenderer::GeometryGroup::ClearPasses | BSBatchRenderer.obj | retail, call graph, high
void BSBatchRenderer__GeometryGroup::ClearPassTextureSlots()
{
    BSBatchRenderer__PassList* list = &PassTextureSlotCollection;
    list->ResetPassList();
    list->m_pCachedListItems = list->pHead;
    list->pHead = 0;
    list->pTail = 0;
    list->Allocator.ItemUpdateArray = 0;
    if (m_pGroupRenderer)
        m_pGroupRenderer->ClearAllGroups(0);
    m_usPassCountLocal = 0;
}

// Frees the owned object pointer if set and clears it to null.
// @fnv 0x00b9a410
// pdb: BSBatchRenderer::GeometryGroup::~GeometryGroup | BSBatchRenderer.obj | retail, call graph, high
BSBatchRenderer__GeometryGroup::~BSBatchRenderer__GeometryGroup()
{
    if (m_pGroupRenderer)
    {
        delete m_pGroupRenderer;
        m_pGroupRenderer = 0;
    }
}

// @fnv 0x00b9a090
// pdb: BSBatchRenderer::PrepareNextRenderPass | BSBatchRenderer.obj | retail, call graph, medium
// pdb params: auiPass, aiBucket, abFirstPass
// pdb locals: bret, uiindex, bisNextBucketInCurrentPass
bool BSBatchRenderer::FindPassBucket(unsigned int& uiGroupKey, int& bucketIndex, bool& alpha)
{
    bool result = true;
    unsigned int groupIndex = 0;
    if (!uiGroupKey)
        result = FindOrCreateGroupBucket(uiGroupKey, bucketIndex);
    else
    {
        RenderPassMap.GetAt(uiGroupKey, groupIndex);
        if (!FindBucketIndex(groupIndex, bucketIndex))
            result = FindOrCreateGroupBucket(uiGroupKey, bucketIndex);
    }
    if (result)
    {
        RenderPassMap.GetAt(uiGroupKey, groupIndex);
        BSBatchRenderer__PassGroup* groups = reinterpret_cast<BSBatchRenderer__PassGroup*>(pRenderPassA);
        BSBatchRenderer__RenderPass* pass =
            reinterpret_cast<BSBatchRenderer__RenderPass*>(groups[groupIndex].buckets[bucketIndex].m_pRenderPass);
        alpha = pass->pInfo->bAlpha;
    }
    return result;
}

// Scans the five 20-byte bucket slots of a group for a non-null pointer and stores the matching slot index in bucketIndex.
// @fnv 0x00b98ae0
// pdb: BSBatchRenderer::PrepareNextRenderPass_SetNextBucket | BSBatchRenderer.obj | debug, call graph, medium
// pdb params: auiIndex, aiBucket
// pdb locals: i
bool BSBatchRenderer::FindBucketIndex(unsigned int groupIndex, int& bucketIndex)
{
    int i = 0;
    do
    {
        unsigned int offset = groupIndex * 104 + i * 20;
        if (*reinterpret_cast<void**>(reinterpret_cast<char*>(pRenderPassA) + offset + 4))
        {
            bucketIndex = i;
            i = 5;
        }
        ++i;
    } while (i < 5);
    return i == 6;
}
class NiTListItem_BSBatchRenderer__GeometryGroup___
{
  public:
    NiTListItem_BSBatchRenderer__GeometryGroup___* m_pkNext;
    NiTListItem_BSBatchRenderer__GeometryGroup___* m_pkPrev;
    BSBatchRenderer__GeometryGroup* m_element;
};
#include "bsbatchrenderer_alpha_pool.inl"

#if !defined(_WIN64)
static_assert(offsetof(BSBatchRenderer, iGroupingAlphas) == 0x34, "group nesting");
static_assert(offsetof(BSBatchRenderer, AlphaGroupList) == 0x78, "sorted alpha groups");
static_assert(offsetof(BSBatchRenderer, pCurrentAlphaGroup) == 0x90, "active alpha groups");
static_assert(sizeof(BSBatchRenderer__GeometryGroup) == 0x24, "alpha group");
static_assert(offsetof(BSBatchRenderer__GeometryGroup, m_fProjectionDepth) == 0x20, "alpha depth");
#endif

// @fnv 0x00b9aec0
void BSBatchRenderer::ReleaseGeometryGroups()
{
    if (iGroupingAlphas > 0 && --iGroupingAlphas > 0)
        return;
    for (unsigned i = 0; i < 2; ++i)
    {
        auto*& group = pCurrentAlphaGroup[i];
        if (group && !group->m_usPassCountLocal)
        {
            BSAlphaPool::Remove(AlphaGroupList[i], group);
            delete group;
        }
        group = nullptr;
    }
    bAlphaGroupZPrePass = false;
}

// @fnv 0x00b64f20
void BSBatchRenderer::ClearAlphaLists(unsigned side)
{
    pAlphaGroupA[side]->ClearPassTextureSlots();
    auto& list = AlphaGroupList[side];
    for (auto* item = list.m_pkHead; item;)
    {
        auto* group = item->m_element;
        item = item->m_pkNext;
        delete group;
    }
    list.FUN_00b71300();
    pCurrentAlphaGroup[side] = nullptr;
}

// @fnv 0x00b99730
// pdb: BSSimpleList<unsigned short>::RemoveHead | BSBatchRenderer.obj | debug, call graph, medium
// pdb locals: pkNext
template <> void BSSimpleList<unsigned short>::RemoveHead()
{
    BSSimpleList<unsigned short>* next = m_pkNext;
    if (next)
    {
        m_pkNext = next->m_pkNext;
        m_item = next->m_item;
        next->m_pkNext = 0;
        next->RemoveAll();
        g_memoryManager.Deallocate(next);
    }
    else
    {
        m_item = 0;
    }
}

// The first list item is embedded. Only overflow nodes go to the game heap.
static BSSimpleList<unsigned short>* AllocatePassIndex(unsigned short item, BSSimpleList<unsigned short>* next)
{
    using Index = BSSimpleList<unsigned short>;
    Index* node = ::new (g_memoryManager.Allocate(sizeof(Index))) Index();
    node->m_item = item;
    node->m_pkNext = next;
    return node;
}

// @fnv 0x00b98e20
template <> void BSSimpleList<unsigned short>::AddHead(const unsigned short& item)
{
    if (!item)
        return;
    if (m_item)
        m_pkNext = AllocatePassIndex(m_item, m_pkNext);
    m_item = item;
}

// Appends a new node holding *elem to the list, reusing a free node from self[3] or allocating one, and updates head, tail and count.
// @fnv 0x00b99840
// src: COMMUNITY 0x00b99840
// pdb: NiTPointerListBase<NiTPointerAllocator<unsigned int>,BSBatchRenderer::GeometryGroup *>::~NiTPointerListBase<NiTPointerAllocator<unsigned int>,BSBatchRenderer::GeometryGroup *> | BSBatchRenderer.obj | debug, object-file run extension, low
void __fastcall PersistentPassList_AddBack(int* self, int, const int* pElement)
{
    int* node = (int*)self[3];
    if (!node)
    {
        // src: GAMEBRYO_SRC
        node = static_cast<int*>(reinterpret_cast<NiTPointerAllocator<unsigned int>*>(self + 4)->Allocate());
    }
    else
    {
        self[3] = *node;
    }

    node[2] = *pElement;
    node[0] = 0;
    node[1] = self[2];

    int* tail = (int*)self[2];
    if (tail)
    {
        *tail = (int)node;
        self[4]++;
        self[2] = (int)node;
    }
    else
    {
        self[4]++;
        self[1] = (int)node;
        self[2] = (int)node;
    }
}

// @fnv 0x00b99990
void __cdecl ClearPassList(BSBatchRenderer__PassList* list, int alphaPass)
{
    if (!list->Allocator.ItemUpdateArray)
        return;
    BSBatchRenderer_EndPass();
    auto* node = static_cast<BatchPassNode*>(list->pHead);
    while (node && node->m_element)
    {
        auto* pass = node->m_element;
        node = node->m_pkNext;
        if (pass->m_pShaderGeometry)
            BSBatchRenderer_RenderPassImmediately(pass, pass->m_usShaderPassType, true, alphaPass != 0, true);
    }
    list->Reset();
    BSBatchRenderer_EndPass();
}

struct FUN_00b99630_Arg
{
    void(__cdecl* fn)();
};

void __cdecl CompareSortPassesByDepth();
void __fastcall SortList(void*, FUN_00b99630_Arg);

extern char DAT_011ffe35;
extern int DAT_011ffe38;

// @fnv 0x00b99a10
// src: COMMUNITY 0x00b99a10
// pdb: BSBatchRenderer::SortAlphaPasses | BSBatchRenderer.obj | retail, upstream name already matches, high
// pdb params: apCamera, abGetSortByClosestPoint
void __fastcall BSBatchRenderer_SortAlphaPasses(char* this_ptr, int, int param_1, char param_2)
{
    DAT_011ffe38 = param_1;
    DAT_011ffe35 = param_2;
    FUN_00b99630_Arg arg = {CompareSortPassesByDepth};
    SortList(*(char**)(this_ptr + 0x70) + 0xc, arg);
    SortList(*(char**)(this_ptr + 0x74) + 0xc, arg);
}

namespace fnv_00b9a5b0
{
struct RenderPassListCollection
{
    BSBatchRenderer__PassList kPassLists[5];
    unsigned int ItemUpdateArray;
    RenderPassListCollection();
    ~RenderPassListCollection();
    static void* operator new[](size_t n)
    {
        return g_memoryManager.Allocate(n);
    }
    static void operator delete[](void* p)
    {
        g_memoryManager.Deallocate(p);
    }
    void AddNode(int bucket, BSBatchPass::RenderPass* pass);
    void AppendNode(int bucket, BSBatchPass::RenderPass* pass);
};
}
using PassGroup_Layout = fnv_00b9a5b0::RenderPassListCollection;
#if !defined(_WIN64)
static_assert(sizeof(PassGroup_Layout) == 0x68, "PC five-bucket pass group");
static_assert(offsetof(PassGroup_Layout, ItemUpdateArray) == 0x64, "PC pass group count");
#endif

// @fnv 0x00b99a50
// pdb: BSBatchRenderer::PassGroup::Clear | BSBatchRenderer.obj | retail, call graph, medium
// pdb params: abReportNotEmpty
// pdb locals: j, cerr
void __fastcall ClearPassGroups(PassGroup_Layout* pThis, int, bool)
{
    for (int j = 0; j < 5; ++j)
    {
        BSBatchRenderer__PassList& kList = pThis->kPassLists[j];
        if (kList.Allocator.ItemUpdateArray > 0)
        {
            kList.ResetPassList();
            kList.m_pCachedListItems = kList.pHead;
            kList.pHead = 0;
            kList.pTail = 0;
            kList.Allocator.ItemUpdateArray = 0;
        }
    }
    pThis->ItemUpdateArray = 0;
}

struct BSBatchRenderer_GroupEntry_00b99bc0
{
    BSBatchRenderer__PassList passLists[5];
    unsigned int ItemUpdateArray;
};

#include "NiTMapIteration.inl"

// Clears each mapped group and removes all active pass indices.
// @fnv 0x00b99bc0
// pdb: BSBatchRenderer::ClearRenderPasses | BSBatchRenderer.obj | retail, call graph (shared callers), medium
// pdb params: abReportUnrendered
// pdb locals: uiindex, uipass, itr
void BSBatchRenderer::ClearAllGroups(int unusedArg)
{
    void* pItem = RenderPassMap.GetFirstPos();
    while (pItem)
    {
        unsigned int key;
        unsigned int iGroupIndex;
        RenderPassMap.GetNext(pItem, key, iGroupIndex);

        BSBatchRenderer_GroupEntry_00b99bc0* group =
            &reinterpret_cast<BSBatchRenderer_GroupEntry_00b99bc0*>(pRenderPassA)[iGroupIndex];
        for (int i = 0; i < 5; ++i)
        {
            BSBatchRenderer__PassList* list = &group->passLists[i];
            if (list->Allocator.ItemUpdateArray > 0)
            {
                list->ResetPassList();
                list->m_pCachedListItems = list->pHead;
                list->pHead = 0;
                list->pTail = 0;
                list->Allocator.ItemUpdateArray = 0;
            }
        }
        group->ItemUpdateArray = 0;
    }

    kActivePassIndexList.RemoveAll();
}

// Returns true when v falls in the ranges 0x1c4-0x1c7, 0x231-0x234, or 0x284-0x287.
// @fnv 0x00b630f0
// src: COMMUNITY 0x00b630f0
bool __cdecl BSShaderAccumulator_IsShadowPass(unsigned int v)
{
    if ((v >= 0x1c4 && v <= 0x1c7) || (v >= 0x231 && v <= 0x234) || (v - 0x284) <= 3)
        return true;
    return false;
}

struct FUN_00e879b0_holder
{
    void CallSlot68WithField(int, int);
};
extern NiRenderer* DAT_011f9508;
// @fnv 0x00b984d0
// src: COMMUNITY 0x00b984d0
// pdb: BSRenderState::SetCullMode | BSRenderState_Xenon.obj | retail, upstream name already matches, high
// pdb params: aeDrawMode, aeLock
void __cdecl BSRenderState_SetCullMode(int aiValue)
{
    reinterpret_cast<FUN_00e879b0_holder*>(static_cast<NiDX9Renderer*>(DAT_011f9508)->pRenderState)
        ->CallSlot68WithField(aiValue, 0);
}

namespace fnv_00b98540 {
struct FUN_00b98540_Dev
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void SetState(unsigned int id, unsigned int value, int a, int b);
};
extern NiDX9Renderer* DAT_011f9508;
extern int DAT_011f94b8;

// If no pending count, sets a device state (0xb5 or 0x9a) based on flag and renderer mode, then adds count to DAT_011ff9d8[20].
// @fnv 0x00b98540
// src: COMMUNITY 0x00b98540
// pdb: BSRenderState::SetAlphaToCoverageEnable | BSRenderState_Xenon.obj | retail, upstream name already matches, high
// pdb params: abEnabled, aeLock
void __cdecl BSRenderState_SetAlphaToCoverageEnable(bool abEnabled, int aeLock)
{
    if (DAT_011ff9d8[20] == 0)
    {
        if (DAT_011f94b8 == 1)
        {
            unsigned int value;
            if (abEnabled)
                value = 0x434f5441;
            else
            {
                float zero = 0.0f;
                value = *(unsigned int*)&zero;
            }
            reinterpret_cast<FUN_00b98540_Dev*>(DAT_011f9508->pRenderState)->SetState(0xb5, value, 0, 0);
            DAT_011ff9d8[20] += aeLock;
            return;
        }
        if (DAT_011f94b8 == 2)
        {
            reinterpret_cast<FUN_00b98540_Dev*>(DAT_011f9508->pRenderState)->SetState(0x9a, (abEnabled ? 0x01000000 : 0) + 0x304d3241, 0, 0);
            DAT_011ff9d8[20] += aeLock;
            return;
        }
    }
    DAT_011ff9d8[20] = DAT_011ff9d8[20] + aeLock;
}
}  // namespace fnv_00b98540

struct Node
{
    Node* m_pkNext;
    Node* m_pkPrev;
    void* m_element;
};

struct FUN_00b99630_shell : public BSBatchRenderer__PassList
{
    void SortList(int(__cdecl* cmp)(const void*, const void*));
};

// Bottom-up merge sort of the linked list using cmp on each node's m_element, rebuilding m_pkNext/m_pkPrev links and updating pHead and pTail.
// @fnv 0x00b99630
void FUN_00b99630_shell::SortList(int(__cdecl* cmp)(const void*, const void*))
{
    ResetPassList();

    if (!pHead)
        return;

    unsigned int uiRunSize = 1;
    unsigned int uiMergeCount;
    Node* tail;

    do
    {
        Node* p = (Node*)pHead;
        pHead = 0;
        tail = 0;
        uiMergeCount = 0;

        while (p)
        {
            uiMergeCount++;
            Node* pRight = p;
            int iLeftCount = 0;
            for (unsigned int i = 0; i < uiRunSize; i++)
            {
                iLeftCount++;
                pRight = pRight->m_pkNext;
                if (!pRight)
                    break;
            }

            int iRightCount = uiRunSize;

            while (iLeftCount > 0 || (iRightCount > 0 && pRight))
            {
                Node* pNode;
                if (iLeftCount == 0)
                {
                    pNode = pRight;
                    pRight = pRight->m_pkNext;
                    iRightCount--;
                }
                else if (iRightCount == 0 || !pRight)
                {
                    pNode = p;
                    p = p->m_pkNext;
                    iLeftCount--;
                }
                else if (cmp(&p->m_element, &pRight->m_element) <= 0)
                {
                    pNode = p;
                    p = p->m_pkNext;
                    iLeftCount--;
                }
                else
                {
                    pNode = pRight;
                    pRight = pRight->m_pkNext;
                    iRightCount--;
                }

                if (tail)
                {
                    tail->m_pkNext = pNode;
                }
                else
                {
                    pHead = pNode;
                }
                pNode->m_pkPrev = tail;
                tail = pNode;
            }

            p = pRight;
        }

        tail->m_pkNext = 0;
        uiRunSize *= 2;
    } while (uiMergeCount != 1);

    pTail = tail;
}

struct NodePoolView
{
    unsigned int count;
    void* AddHead();
};
struct FUN_00b99890_Node
{
    FUN_00b99890_Node* next;
    FUN_00b99890_Node* prev;
    unsigned int item;
};
struct FUN_00b99890_List
{
    int pad;
    FUN_00b99890_Node* head;
    FUN_00b99890_Node* tail;
    FUN_00b99890_Node* freeList;
    NodePoolView pool;
};
// Takes a node from the free list or pool, stores the value, and links it at the head of the list, updating tail when empty.
// @fnv 0x00b99890
// pdb: NiTPointerListBase<NiTPointerAllocator<unsigned int>,BSBatchRenderer::GeometryGroup *>::AddTail | BSBatchRenderer.obj | debug, object-file run extension, low
// pdb params: element
// pdb locals: pkNode
void __fastcall PushFront(FUN_00b99890_List* list, int, unsigned int* value)
{
    FUN_00b99890_Node* node = list->freeList;
    if (!node)
        node = (FUN_00b99890_Node*)list->pool.AddHead();
    else
        list->freeList = node->next;
    node->item = *value;
    node->next = list->head;
    node->prev = 0;
    if (list->head)
    {
        list->head->prev = node;
        list->pool.count++;
        list->head = node;
    }
    else
    {
        list->pool.count++;
        list->tail = node;
        list->head = node;
    }
}

struct FUN_00b998e0
{
    int a;
    int b;
    int c;
    FUN_00b998e0();
};
// @fnv 0x00b998e0
FUN_00b998e0::FUN_00b998e0()
{
    c = 0;
    a = 0;
    b = 0;
}

// @fnv 0x00b99b70
// pdb: BSBatchRenderer::PassGroup::RemoveHead | BSBatchRenderer.obj | debug, object-file run extension, low
// pdb params: aiBucket
BSBatchRenderer__PassList* __fastcall DestroyPassList(BSBatchRenderer__PassList* p, int, unsigned int flags)
{
    p->BSBatchRenderer__PassList::~BSBatchRenderer__PassList();
    if (flags & 1)
        g_memoryManager.Deallocate(p);
    return p;
}

// @fnv 0x00b99bb0
fnv_00b9a5b0::RenderPassListCollection::~RenderPassListCollection() = default;

namespace fnv_00b9a3c0 {
struct PassGroup_Layout
{
    int x[26];
    void ClearPassGroups(bool);
};


// @fnv 0x00b9a3c0
// src: COMMUNITY 0x00b9a3c0
// pdb: BSBatchRenderer::SkipNextRenderPass | BSBatchRenderer.obj | retail, upstream name already matches, high
// pdb params: auiPass, aiBucket, abFirstPass, abAlphaPass
// pdb locals: bret, uiindex
bool __fastcall BSBatchRenderer_SkipNextRenderPass(BSBatchRenderer* pThis, int, unsigned int& auiPass, int& aiBucket, bool& abFlag, bool)
{
    unsigned int idx = 0;
    pThis->RenderPassMap.GetAt(auiPass, idx);
    PassGroup_Layout* pGroups = static_cast<PassGroup_Layout*>(pThis->pRenderPassA);
    ((PassGroup_Layout*)((char*)pGroups + idx * 0x68))->ClearPassGroups(false);
    return pThis->FindPassBucket(auiPass, aiBucket, abFlag);
}
}  // namespace fnv_00b9a3c0

struct FUN_00b9a4d0_Owner
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void Notify(int a, int b, int c);
    unsigned char pad[0x28];
    BSSimpleList<unsigned short> list;
};
struct FUN_00b9a4d0_Obj
{
    unsigned char flags;
    unsigned char pad1;
    unsigned short count;
    unsigned int pad4;
    FUN_00b9a4d0_Owner* owner;
    BSBatchRenderer__PassList passList;
};
void __cdecl ClearPassList(BSBatchRenderer__PassList*, int);

// If flags bit 0 is set, forwards arg to ClearPassList on passList; otherwise notifies owner with (1, 0x2f1, arg); then clears owner's list and resets count to 0.
// @fnv 0x00b9a4d0
// src: COMMUNITY 0x00b9a4d0
// pdb: BSBatchRenderer::GeometryGroup::Render | BSBatchRenderer.obj | retail, upstream name already matches, high
// pdb params: abAlphaPass
void __fastcall BSBatchRenderer_GeometryGroup_Render(FUN_00b9a4d0_Obj* self, int unused, int arg)
{
    if ((self->flags & 1) > 0)
        ClearPassList(&self->passList, arg);
    else if (self->owner)
        self->owner->Notify(1, 0x2f1, arg);
    if (self->owner)
        self->owner->list.RemoveAll();
    self->count = 0;
}

// @fnv 0x00b9a530
fnv_00b9a5b0::RenderPassListCollection::RenderPassListCollection() : ItemUpdateArray(0)
{
}

struct MyPassList : public BSBatchRenderer__PassList
{
    MyPassList()
    {
        pHead = 0;
        pTail = 0;
        m_pCachedListItems = 0;
    }
    void Clear()
    {
        ResetPassList();
        m_pCachedListItems = pHead;
        pHead = 0;
        pTail = 0;
        Allocator.ItemUpdateArray = 0;
    }
};

struct FUN_00b9a560
{
    char b0;
    short s2;
    void* p4;
    void* p8;
    MyPassList passList;

    FUN_00b9a560(void* p);
    ~FUN_00b9a560();
};

// Initializes the object: clears b0, p8 and s2, stores p in p4, and clears passList.
// @fnv 0x00b9a560
// pdb: BSBatchRenderer::GeometryGroup::GeometryGroup | BSBatchRenderer.obj | retail, object-file run extension, low
// pdb params: auiPassCount
FUN_00b9a560::FUN_00b9a560(void* p)
{
    b0 = 0;
    p8 = 0;
    p4 = p;
    s2 = 0;
    passList.Clear();
}

struct GlobalObjectO2_00a7b610
{
    int x;
};
extern GlobalObjectO2_00a7b610 g_011ffe3c;
// @fnv 0x00b9aa70
// src: XBOX_PDB 0x00b9aa70
GlobalObjectO2_00a7b610* __cdecl BSBatchRenderer_GetRTTI()
{
    return &g_011ffe3c;
}


struct PassListStandin
{
    void PersistentPassList_AddBack(void*);
    void PushFront(void*);
};

// @fnv 0x00b9abc0
void __fastcall DispatchPass(void* pThis, int dummy, void* pPass, bool bFlag)
{
    unsigned char* pBytes = (unsigned char*)pThis;
    if ((pBytes[0] & 1u) > 0)
    {
        if (bFlag)
        {
            ((PassListStandin*)(pBytes + 0xc))->PushFront(&pPass);
        }
        else
        {
            ((PassListStandin*)(pBytes + 0xc))->PersistentPassList_AddBack(&pPass);
        }
    }
    else
    {
        if (*(void**)(pBytes + 8) == 0)
        {
            *(void**)(pBytes + 8) = new BSBatchRenderer(*(unsigned int*)(pBytes + 4), 0x64);
        }
        BSBatchRenderer* pObj = *(BSBatchRenderer**)(pBytes + 8);
        typedef void(__thiscall* AddPass)(BSBatchRenderer*, void*, unsigned int);
        reinterpret_cast<AddPass>((*reinterpret_cast<void***>(pObj))[35])(
            pObj, pPass, *(unsigned short*)((char*)pPass + 4));
    }
    (*(unsigned short*)(pBytes + 2))++;
}

extern char DAT_011ffe35;
extern int DAT_011ffe38;
struct SortCamera
{
    char pad[0x68];
    float m00, m01, m02;
    float m10, m11, m12;
    float m20, m21, m22;
    NiPoint3 GetWorldTranslation() const
    {
        NiPoint3 kPt;
        kPt.x = m00;
        kPt.y = m10;
        kPt.z = m20;
        return kPt;
    }
};
struct SortGeom
{
    char pad[0x20];
    const NiBound* pWorldBound;
    const NiBound& GetBoundingVolume() const
    {
        return pWorldBound ? *pWorldBound : ::DAT_011f4288;
    }
};
struct SortPass
{
    SortGeom* pGeom;
};
// @fnv 0x00b98b20
// pdb: BSBatchRenderer::PrepareNextRenderPass_CheckFirstPass | BSBatchRenderer.obj | debug, object-file run extension, low
// pdb params: auiIndex, aiBucket, abFirstPass
int __cdecl CompareSortPassesByDepth(const void* apA, const void* apB)
{
    SortPass* pA = *(SortPass**)apA;
    SortPass* pB = *(SortPass**)apB;
    NiPoint3 kWorldPosition = ((SortCamera*)DAT_011ffe38)->GetWorldTranslation();
    const NiBound& boundA = pA->pGeom->GetBoundingVolume();
    const NiBound& boundB = pB->pGeom->GetBoundingVolume();
    float fDepthB, fDepthA;
    if (DAT_011ffe35)
    {
        fDepthA = boundA.m_kCenter.Dot(kWorldPosition) - boundA.m_fRadius;
        fDepthB = boundB.m_kCenter.Dot(kWorldPosition) - boundB.m_fRadius;
    }
    else
    {
        fDepthA = boundA.m_kCenter.Dot(kWorldPosition);
        fDepthB = boundB.m_kCenter.Dot(kWorldPosition);
    }
    if (fDepthA == fDepthB)
        return 0;
    if (fDepthA < fDepthB)
        return 1;
    return -1;
}

namespace BSBatchPass
{
    BSShader* currentShader = nullptr;
    unsigned int currentPass = 0;
    bool firstPass = true;
}

#if !defined(_WIN64)
static_assert(offsetof(NiDX9Renderer, pD3DDevice) == 0x288, "PC renderer device");
static_assert(offsetof(BSShader, iShaderType) == 0x68, "PC shader type");
#endif

// @fnv 0x00b988e0
void __cdecl BSBatchRenderer_EndPass()
{
    using namespace BSBatchPass;
    if (currentShader)
    {
        currentShader->RestoreTechnique(currentPass);
        if (!firstPass)
            currentShader->StopMultiPass();

        // These techniques override the mip bias for one texture sampler.
        const unsigned int pass = currentPass;
        if (pass == 0xfe || pass == 0x10b || pass == 0x230)
        {
            auto* renderer = static_cast<NiDX9Renderer*>(NiRenderer::ms_pRenderer);
            renderer->pD3DDevice->SetSamplerState(pass == 0x230 ? 2 : 7, D3DSAMP_MIPMAPLODBIAS, 0);
        }
    }
    currentPass = 0;
    currentShader = nullptr;
}

void __stdcall Lighting30Shader_DisableNonVolatileConstantsForPass(unsigned int);
short DAT_011ae63c = -1;
NiD3DPass* DAT_0126f74c = nullptr;
void* BSStageState::textures[16] = {};
unsigned int BSStageState::maxAnisotropy = 1;
// @fnv 0x00b99390
void __cdecl SetShaderPass(unsigned int pass, BSShader* shader)
{
    BSBatchRenderer_EndPass();
    DAT_011ae63c = -1;
    shader->SetRenderPass(pass);
    for (int i = 0; i < 16; i++)
        BSStageState::textures[i] = nullptr;
    switch (pass)
    {
    case 0xfc:
    case 0xfd:
        BSBatchPass::SetupADT(*shader);
        BSRenderState_SetZEnable(true, 0);
        break;
    case 0x102:
        BSBatchPass::SetupADT(*shader);
        break;
    case 0xca:
    case 0xd1:
        BSBatchPass::SetupADT4(*shader);
        break;
    default:
        shader->Func_63(pass);
        shader->Func_62(pass);
        shader->RestoreSavedStates(pass);
        break;
    }
    shader->SetShaders(static_cast<BSShaderManager::RenderPassType>(pass));
    BSBatchPass::currentPass = pass;
    BSBatchPass::currentShader = shader;
    BSBatchPass::firstPass = true;
}

namespace fnv_00b994f0 {
struct Geom_b994f0;
struct Handler_b994f0
{
    bool NiDX9Renderer_IsHardwareSkinned(Geom_b994f0*, int);
};
}
namespace fnv_00b99110 {
void __cdecl BSBatchRenderer_RenderPassImmediately_Skinned(BSBatchPass::RenderPass*, bool, bool, bool);
}
void __cdecl DrawGeometryPass(BSBatchPass::RenderPass*, bool, bool, bool);
extern bool DAT_011f9421;
// PC zero-initialized borrowed draw pass, distinct from the cached shader pass.
BSBatchPass::RenderPass* DAT_011f91e0 = nullptr;
unsigned int DAT_011f91e4 = 0;

// @fnv 0x00b994f0
// src: XBOX_PDB 0x00b994f0
// pdb: BSBatchRenderer::RenderPassImmediately | BSBatchRenderer.obj | retail, upstream name already matches, high
// pdb params: prenderpass, uicurrentPass, balphaTest, abAlphaPass, abGeometryRenderStates
// pdb locals: bfirstpass, pshader
void __cdecl BSBatchRenderer_RenderPassImmediately(BSBatchPass::RenderPass* prenderpass, unsigned int uicurrentPass, bool balphaTest, bool abAlphaPass,
                  bool abGeometryRenderStates)
{
    if (prenderpass->m_usShaderPassType != uicurrentPass)
        return;
    DAT_011f91e4 = uicurrentPass;
    DAT_011f91e0 = prenderpass;
    auto* geometry = prenderpass->m_pShaderGeometry;
    auto* pshader = static_cast<BSShader*>(geometry->m_spShader);
    bool bfirstpass = false;
    if (BSBatchPass::currentPass != uicurrentPass || uicurrentPass == 0x2f6 || pshader != BSBatchPass::currentShader)
    {
        bfirstpass = true;
        SetShaderPass(uicurrentPass, pshader);
    }
    if (DAT_011f9421)
    {
        const auto* alpha = static_cast<NiAlphaProperty*>(geometry->m_PropertyState.m_aspProps[0]);
        fnv_00b98540::BSRenderState_SetAlphaToCoverageEnable(alpha && (alpha->m_uFlags & 0x200), 0);
    }
    auto* renderer = reinterpret_cast<fnv_00b994f0::Handler_b994f0*>(DAT_011f9508);
    if (renderer->NiDX9Renderer_IsHardwareSkinned(reinterpret_cast<fnv_00b994f0::Geom_b994f0*>(geometry), 0))
    {
        fnv_00b99110::BSBatchRenderer_RenderPassImmediately_Skinned(prenderpass, balphaTest, abAlphaPass, abGeometryRenderStates);
    }
    else if (geometry->IsParticlesGeom() || geometry->IsLineGeometry())
    {
        geometry->RenderImmediate(NiRenderer::ms_pRenderer);
    }
    else
    {
        DrawGeometryPass(prenderpass, balphaTest, abAlphaPass, abGeometryRenderStates);
    }
    if (bfirstpass && BSBatchPass::currentShader)
    {
        BSShader* shader = BSBatchPass::currentShader;
        if (shader->iShaderType >= 1 && shader->iShaderType <= 5)
            BSBatchPass::DisableNonVolatileConstants(*shader, static_cast<int>(uicurrentPass));
        else if (shader->iShaderType == 0x11)
            Lighting30Shader_DisableNonVolatileConstantsForPass(uicurrentPass);
    }
}

namespace fnv_00b9aa80 {
extern MemoryManager _g_memoryManager;

struct FUN_00bd9150_Inst
{
    void Runtime_ReleaseStorage_00bd9150();
};


}  // namespace fnv_00b9aa80

// @fnv 0x00b9aa80
// pdb: BSBatchRenderer::~BSBatchRenderer | BSBatchRenderer.obj | retail, upstream name already matches, high
// pdb locals: i
BSBatchRenderer::~BSBatchRenderer()
{
    ClearAllGroups(0);
    delete[] static_cast<PassGroup_Layout*>(pRenderPassA);
    fnv_00b9aa80::FUN_00bd9150_Inst* pInstance =
        reinterpret_cast<fnv_00b9aa80::FUN_00bd9150_Inst*>(pInstanceRenderer);
    uiRenderPassCount = 0;
    if (pInstance)
    {
        pInstance->Runtime_ReleaseStorage_00bd9150();
        fnv_00b9aa80::_g_memoryManager.Deallocate(pInstance);
        pInstanceRenderer = 0;
    }
    for (unsigned int i = 0; i < 13; i++)
    {
        BSBatchRenderer__GeometryGroup* group = pGeometryGroupsA[i];
        if (group)
        {
            group->~BSBatchRenderer__GeometryGroup();
            fnv_00b9aa80::_g_memoryManager.Deallocate(group);
        }
    }
    BSBatchRenderer__GeometryGroup* a = pAlphaGroupA[0];
    if (a)
    {
        a->~BSBatchRenderer__GeometryGroup();
        fnv_00b9aa80::_g_memoryManager.Deallocate(a);
    }
    a = pAlphaGroupA[1];
    if (a)
    {
        a->~BSBatchRenderer__GeometryGroup();
        fnv_00b9aa80::_g_memoryManager.Deallocate(a);
    }
}


// @fnv 0x00b98c80
float BSBatchRenderer::ComputeAlphaDepth(unsigned side, const NiCamera* camera, bool closest) const
{
    const auto& list = AlphaGroupList[side];
    const auto* group = pAlphaGroupA[side];
    if (!group->m_usPassCountLocal)
        return list.m_kItemCount.m_uiCount ? list.m_pkHead->m_element->m_fProjectionDepth : -FLT_MAX;

    using Node = NiTListItem<SortPass*>;
    const auto* node = static_cast<const Node*>(group->PassTextureSlotCollection.pHead);
    const NiBound& bound = node->m_element->pGeom->GetBoundingVolume();
    const auto& r = camera->m_kWorld.m_Rotate.m_pEntry;
    const NiPoint3& center = bound.m_kCenter;
    float depth = r[0][0] * center.x + r[1][0] * center.y + r[2][0] * center.z;
    if (closest)
        depth -= bound.m_fRadius;
    if (!list.m_kItemCount.m_uiCount)
        return depth;
    // 0x00404010 returns the second input on equality or an unordered comparison.
    const float sortedDepth = list.m_pkHead->m_element->m_fProjectionDepth;
    return sortedDepth > depth ? sortedDepth : depth;
}

// Renders one geometry pass: bind the geometry's transform and render data, run the pass-specific
// shader setup (switch on the pass id), then draw and finish.
struct RenderTransform
{
    unsigned int state0, state4, state8, stateC, state10, state14, state18;
};
struct RenderData
{
    unsigned int unk00, unk04, unk08, unk0c, unk10, unk14, unk18, unk1c;
    unsigned int unk20, unk24, unk28, unk2c, unk30;
    unsigned int drawData;
};
struct RenderShader;
struct RenderGeometry
{
    virtual void v00(), v01(), v02(), v03(), v04(), v05(), v06(), v07();
    virtual void v08(), v09(), v0a(), v0b(), v0c(), v0d(), v0e(), v0f();
    virtual void v10(), v11(), v12(), v13(), v14(), v15(), v16(), v17();
    virtual void v18(), v19(), v1a(), v1b(), v1c(), v1d(), v1e(), v1f();
    virtual void v20(), v21(), v22(), v23(), v24(), v25(), v26(), v27();
    virtual void v28(), v29(), v2a(), v2b(), v2c(), v2d(), v2e(), v2f();
    virtual void v30(), v31(), v32(), v33(), v34(), v35(), v36(), v37();
    virtual void Finish(void*);
    unsigned int unk04, unk08, unk0c, unk10, unk14, unk18, unk1c, unk20;
    unsigned int unk24, unk28, unk2c, unk30, unk34, unk38, unk3c, unk40;
    unsigned int unk44, unk48, unk4c, unk50, unk54, unk58, unk5c, unk60;
    unsigned int unk64, unk68, unk6c, unk70, unk74, unk78, unk7c, unk80;
    unsigned int unk84, unk88, unk8c, unk90, unk94, unk98;
    RenderTransform world;
    RenderData* data;
    unsigned int unkbc;
    RenderShader* shader;
};
struct RenderShader
{
    virtual void v00(), v01(), v02(), v03(), v04(), v05(), v06(), v07();
    virtual void v08(), v09(), v0a(), v0b(), v0c(), v0d(), v0e(), v0f();
    virtual void v10(), v11(), v12(), v13(), v14(), v15(), v16(), v17();
    virtual void v18(), v19(), v1a();
    virtual void Draw(RenderGeometry*, int, unsigned int, RenderTransform*);
    virtual void v1c(), v1d();
    virtual void PrepareA(RenderTransform*);
    virtual void PrepareB(RenderTransform*);
    virtual void UpdateA(RenderTransform*);
    virtual void UpdateB(RenderTransform*);
    virtual void UpdateActorPresentation(RenderTransform*, bool);
    virtual void Finish(RenderTransform*);
    virtual void v24(), v25(), v26(), v27(), v28(), v29(), v2a(), v2b();
    virtual void v2c(), v2d(), v2e(), v2f(), v30(), v31(), v32(), v33();
    virtual void v34(), v35(), v36(), v37(), v38(), v39(), v3a(), v3b();
    virtual void v3c(), v3d(), v3e(), v3f(), v40(), v41(), v42(), v43();
    virtual void Reset(RenderTransform*);
    void ShadowLightShader_Setup_ADT_Opt(RenderTransform*);
    void SetupTextureStages(RenderTransform*);
    void SetupShaderPasses(RenderTransform*);
    void ShadowLightShader_Setup_ADT_PxOpt(RenderTransform*);
};
struct RenderSetup
{
    void ProcessCollector(void*, RenderData*, void*, bool, unsigned int, unsigned int);
};
struct RenderManager
{
    unsigned int unk000, unk004, unk008;
    RenderTransform* current;
    unsigned int unk010, unk014, unk018, unk01c, unk020, unk024, unk028, unk02c;
    unsigned int unk030, unk034, unk038, unk03c, unk040, unk044, unk048, unk04c;
    unsigned int unk050, unk054, unk058, unk05c, unk060, unk064, unk068, unk06c;
    unsigned int unk070, unk074, unk078, unk07c, unk080, unk084, unk088, unk08c;
    unsigned int unk090, unk094, unk098, unk09c, unk0a0, unk0a4, unk0a8, unk0ac;
    unsigned int unk0b0, unk0b4, unk0b8, unk0bc, unk0c0, unk0c4, unk0c8, unk0cc;
    unsigned int unk0d0, unk0d4, unk0d8, unk0dc, unk0e0, unk0e4, unk0e8, unk0ec;
    unsigned int unk0f0, unk0f4, unk0f8, unk0fc, unk100, unk104, unk108, unk10c;
    unsigned int unk110, unk114, unk118, unk11c, unk120, unk124, unk128, unk12c;
    unsigned int unk130, unk134, unk138, unk13c, unk140, unk144, unk148, unk14c;
    unsigned int unk150, unk154, unk158, unk15c, unk160, unk164, unk168, unk16c;
    unsigned int unk170, unk174, unk178, unk17c, unk180, unk184, unk188, unk18c;
    unsigned int unk190, unk194, unk198, unk19c, unk1a0, unk1a4, unk1a8, unk1ac;
    unsigned int unk1b0, unk1b4, unk1b8, unk1bc, unk1c0, unk1c4, unk1c8, unk1cc;
    unsigned int unk1d0, unk1d4, unk1d8, unk1dc, unk1e0, unk1e4, unk1e8, unk1ec;
    unsigned int unk1f0, unk1f4, unk1f8, unk1fc, unk200, unk204, unk208, unk20c;
    unsigned int unk210, unk214, unk218, unk21c, unk220, unk224, unk228, unk22c;
    unsigned int unk230, unk234, unk238, unk23c, unk240, unk244, unk248, unk24c;
    unsigned int unk250, unk254, unk258, unk25c, unk260, unk264, unk268, unk26c;
    unsigned int unk270, unk274, unk278, unk27c, unk280, unk284, unk288, unk28c;
    unsigned int unk290, unk294, unk298, unk29c, unk2a0, unk2a4, unk2a8, unk2ac;
    unsigned int unk2b0, unk2b4, unk2b8, unk2bc, unk2c0, unk2c4, unk2c8, unk2cc;
    unsigned int unk2d0, unk2d4, unk2d8, unk2dc, unk2e0, unk2e4, unk2e8, unk2ec;
    unsigned int unk2f0, unk2f4, unk2f8, unk2fc, unk300, unk304, unk308, unk30c;
    unsigned int unk310, unk314, unk318, unk31c, unk320, unk324, unk328, unk32c;
    unsigned int unk330, unk334, unk338, unk33c, unk340, unk344, unk348, unk34c;
    unsigned int unk350, unk354, unk358, unk35c, unk360, unk364, unk368, unk36c;
    unsigned int unk370, unk374, unk378, unk37c, unk380, unk384, unk388, unk38c;
    unsigned int unk390, unk394, unk398, unk39c, unk3a0, unk3a4, unk3a8, unk3ac;
    unsigned int unk3b0, unk3b4, unk3b8, unk3bc, unk3c0, unk3c4, unk3c8, unk3cc;
    unsigned int unk3d0, unk3d4, unk3d8, unk3dc, unk3e0, unk3e4, unk3e8, unk3ec;
    unsigned int unk3f0, unk3f4, unk3f8, unk3fc, unk400, unk404, unk408, unk40c;
    unsigned int unk410, unk414, unk418, unk41c, unk420, unk424, unk428, unk42c;
    unsigned int unk430, unk434, unk438, unk43c, unk440, unk444, unk448, unk44c;
    unsigned int unk450, unk454, unk458, unk45c, unk460, unk464, unk468, unk46c;
    unsigned int unk470, unk474, unk478, unk47c, unk480, unk484, unk488, unk48c;
    unsigned int unk490, unk494, unk498, unk49c, unk4a0, unk4a4, unk4a8, unk4ac;
    unsigned int unk4b0, unk4b4, unk4b8, unk4bc, unk4c0, unk4c4, unk4c8, unk4cc;
    unsigned int unk4d0, unk4d4, unk4d8, unk4dc, unk4e0, unk4e4, unk4e8, unk4ec;
    unsigned int unk4f0, unk4f4, unk4f8, unk4fc, unk500, unk504, unk508, unk50c;
    unsigned int unk510, unk514, unk518, unk51c, unk520, unk524, unk528, unk52c;
    unsigned int unk530, unk534, unk538, unk53c, unk540, unk544, unk548, unk54c;
    unsigned int unk550, unk554, unk558, unk55c, unk560, unk564, unk568, unk56c;
    unsigned int unk570, unk574, unk578, unk57c, unk580, unk584, unk588, unk58c;
    unsigned int unk590, unk594, unk598, unk59c, unk5a0, unk5a4, unk5a8, unk5ac;
    unsigned int unk5b0, unk5b4, unk5b8, unk5bc, unk5c0, unk5c4, unk5c8, unk5cc;
    unsigned int unk5d0, unk5d4, unk5d8, unk5dc, unk5e0, unk5e4, unk5e8, unk5ec;
    unsigned int unk5f0, unk5f4, unk5f8, unk5fc, unk600, unk604, unk608, unk60c;
    unsigned int unk610, unk614, unk618, unk61c, unk620, unk624, unk628, unk62c;
    unsigned int unk630, unk634, unk638, unk63c, unk640, unk644, unk648, unk64c;
    unsigned int unk650, unk654, unk658, unk65c, unk660, unk664, unk668, unk66c;
    unsigned int unk670, unk674, unk678, unk67c, unk680, unk684, unk688, unk68c;
    unsigned int unk690, unk694, unk698, unk69c, unk6a0, unk6a4, unk6a8, unk6ac;
    unsigned int unk6b0, unk6b4, unk6b8, unk6bc, unk6c0, unk6c4, unk6c8, unk6cc;
    unsigned int unk6d0, unk6d4, unk6d8, unk6dc, unk6e0, unk6e4, unk6e8, unk6ec;
    unsigned int unk6f0, unk6f4, unk6f8, unk6fc, unk700, unk704, unk708, unk70c;
    unsigned int unk710, unk714, unk718, unk71c, unk720, unk724, unk728, unk72c;
    unsigned int unk730, unk734, unk738, unk73c, unk740, unk744, unk748, unk74c;
    unsigned int unk750, unk754, unk758, unk75c, unk760, unk764, unk768, unk76c;
    unsigned int unk770, unk774, unk778, unk77c, unk780, unk784, unk788, unk78c;
    unsigned int unk790, unk794, unk798, unk79c, unk7a0, unk7a4, unk7a8, unk7ac;
    unsigned int unk7b0, unk7b4, unk7b8, unk7bc, unk7c0, unk7c4, unk7c8, unk7cc;
    unsigned int unk7d0, unk7d4, unk7d8, unk7dc, unk7e0, unk7e4, unk7e8, unk7ec;
    unsigned int unk7f0, unk7f4, unk7f8, unk7fc, unk800, unk804, unk808, unk80c;
    unsigned int unk810, unk814, unk818, unk81c, unk820, unk824, unk828, unk82c;
    unsigned int unk830, unk834, unk838, unk83c, unk840, unk844, unk848, unk84c;
    unsigned int unk850, unk854, unk858, unk85c, unk860, unk864, unk868, unk86c;
    unsigned int unk870, unk874, unk878, unk87c, unk880, unk884, unk888, unk88c;
    unsigned int unk890, unk894, unk898, unk89c, unk8a0, unk8a4, unk8a8;
    RenderSetup* setup;
    void* group;
};
extern RenderManager* DAT_011f4748;
bool __cdecl BSShaderAccumulator_IsShadowPass(unsigned int);
// Exe 0x00b98e80: unit-local ShaderPassEntry view; declarations and layout are preserved.

// Sets the manager's current transform, prepares the shader for the pass id, applies optional updates, draws the geometry and finishes the shader.
// @fnv 0x00b98e80
// pdb: BSBatchRenderer::RenderPassImmediately_Standard | BSBatchRenderer.obj | retail, call graph, medium
// pdb params: apRenderPass, abAlphaTest, abAlphaPass, abGeometryRenderStates
// pdb locals: pgeometry, prenderer, ppropState, pbuffData, pshader, pgeomData, uipass
void __cdecl DrawGeometryPass(BSShaderProperty::ShaderPassEntry* pass, bool updateB, bool updateA, bool updateAlpha)
{
    unsigned int id = pass->m_usShaderPassType;
    RenderManager* manager = DAT_011f4748;
    RenderGeometry* geometry = reinterpret_cast<RenderGeometry*>(pass->m_pShaderGeometry);
    RenderShader* shader = geometry->shader;
    RenderData* data = geometry->data;
    RenderTransform* world = &geometry->world;
    manager->current = world;
    manager->unk010 = 0;
    manager->setup->ProcessCollector(manager->group, data, 0, false, 0, 0);
    unsigned int drawData = data->drawData;
    switch (id)
    {
    case 252:
    case 253:
        shader->ShadowLightShader_Setup_ADT_Opt(world);
        if (updateB)
            shader->UpdateB(world);
        if (updateA)
            shader->UpdateA(world);
        break;
    case 258:
        shader->ShadowLightShader_Setup_ADT_PxOpt(world);
        if (updateB)
            shader->UpdateB(world);
        if (updateA)
            shader->UpdateA(world);
        break;
    case 202:
        shader->SetupTextureStages(world);
        if (updateB)
            shader->UpdateB(world);
        if (updateA)
            shader->UpdateA(world);
        if (updateAlpha)
            shader->UpdateActorPresentation(world, pass->m_bIsBest);
        break;
    case 209:
        shader->SetupShaderPasses(world);
        if (updateB)
            shader->UpdateB(world);
        if (updateA)
            shader->UpdateA(world);
        if (updateAlpha)
            shader->UpdateActorPresentation(world, pass->m_bIsBest);
        break;
    default:
        shader->PrepareA(world);
        shader->PrepareB(world);
        if (pass->m_bIsBest)
        {
            if (updateA && !BSShaderAccumulator_IsShadowPass(id))
                shader->UpdateA(world);
            if (updateB && !(id >= 4 && id <= 5) && !(id >= 14 && id <= 15) && id != 570)
                shader->UpdateB(world);
        }
        else if (BSBatchPass::firstPass && !BSShaderAccumulator_IsShadowPass(id))
        {
            shader->Reset(world);
            BSBatchPass::firstPass = false;
        }
        if (updateAlpha)
            shader->UpdateActorPresentation(world, pass->m_bIsBest);
        break;
    }
    shader->Draw(geometry, 0, drawData, world);
    geometry->Finish(manager);
    shader->Finish(world);
}

void FUN_00b71300();
// @fnv 0x00b998f0
// src: GUESS 0x00b998f0 (confidence: low)
void BSBatchRenderer_ForwardCall_00b998f0()
{
    FUN_00b71300();
}

// @fnv 0x00b9ac80
void BSBatchRenderer::AddSortedGroup(const NiBound& bound, bool zPrepass,
                                     const NiCamera* camera, bool closest)
{
    if (!iGroupingAlphas && camera)
    {
        // PC 0x00b9ad40: project onto column zero of the world rotation,
        // not the camera's position. Both queues use this same sort depth.
        const auto& rotation = camera->m_kWorld.m_Rotate.m_pEntry;
        const auto& center = bound.m_kCenter;
        float depth = center.x * rotation[0][0] + center.y * rotation[1][0] + center.z * rotation[2][0];
        if (closest)
            depth -= bound.m_fRadius;

        // Allocate from the game's global new/delete pair; only list entries
        // belong to the shared pointer pool. Publish both groups together.
        std::unique_ptr<BSBatchRenderer__GeometryGroup> groups[2];
        for (auto& group : groups)
        {
            group.reset(new BSBatchRenderer__GeometryGroup{});
            group->auiGroupKey = 0x2f7;
            group->ClearPassTextureSlots();
            group->m_fProjectionDepth = depth;
            group->m_ucEntryType = zPrepass ? 0 : 1;
        }
        BSAlphaPool::InsertSorted(AlphaGroupList[0], groups[0].get());
        try
        {
            BSAlphaPool::InsertSorted(AlphaGroupList[1], groups[1].get());
        }
        catch (...)
        {
            BSAlphaPool::Remove(AlphaGroupList[0], groups[0].get());
            throw;
        }
        for (unsigned i = 0; i < 2; ++i)
            pCurrentAlphaGroup[i] = groups[i].release();
        bAlphaGroupZPrePass = zPrepass;
    }
    ++iGroupingAlphas;
}


// When a list value is in range, removes the head, looks up that value, and calls FUN_00b98ae0.
// @fnv 0x00b99900
// src: COMMUNITY 0x00b99900
// pdb: BSBatchRenderer::PrepareNextRenderPass_SetNextPass | BSBatchRenderer.obj | retail, upstream name already matches, high
// pdb params: auiPass, aiBucket
// pdb locals: pklist, uiindex
bool __fastcall BSBatchRenderer_PrepareNextRenderPass_SetNextPass(BSBatchRenderer* pThis, int, unsigned int& ruiPass, int iSubBucketIndex)
{
    BSSimpleList<unsigned short>* pkList = &pThis->kActivePassIndexList;
    if (!pkList->m_pkNext && !pkList->m_item)
        return false;

    ruiPass = pkList->m_item;
    while (ruiPass < pThis->uiCurrentFirstPass)
    {
        pkList = pkList->m_pkNext;
        if (!pkList)
            return false;
        ruiPass = pkList->m_item;
    }
    if (ruiPass > pThis->uiCurrentLastPass)
        return false;

    {
        pThis->kActivePassIndexList.RemoveHead();
        unsigned int uiValue = 0;
        pThis->RenderPassMap.GetAt(ruiPass, uiValue);
        return pThis->FindBucketIndex(uiValue, *reinterpret_cast<int*>(iSubBucketIndex));
    }
}

namespace fnv_00b99110 {
extern bool __cdecl BSShaderAccumulator_IsShadowPass(unsigned int);
struct DrawPartition
{
    unsigned int unk00;
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int vertexData;
};
struct PartitionFlags
{
    unsigned char active, continuation, unk2, unk3;
};
struct SkinData
{
    unsigned int unk0, unk4, count;
    DrawPartition* partitions;
};
extern unsigned int DAT_011f49d8;
struct SkinInstance
{
    virtual void v0();
    virtual void v1();
    virtual void* GetType();
    unsigned int unk4, unk8;
    SkinData* data;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    unsigned int unk30;
    unsigned int unk34;
    PartitionFlags* flags;
};
struct DrawShader;
struct DrawGeometry
{
    unsigned int unk00;
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1c;
    const NiBound* worldBound;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    unsigned int unk30;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    unsigned int unk44;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    unsigned int unk5c;
    unsigned int unk60;
    unsigned int unk64;
    unsigned int unk68;
    unsigned int unk6c;
    unsigned int unk70;
    unsigned int unk74;
    unsigned int unk78;
    unsigned int unk7c;
    unsigned int unk80;
    unsigned int unk84;
    unsigned int unk88;
    unsigned int unk8c;
    unsigned int unk90;
    unsigned int unk94;
    unsigned int unk98;
    unsigned int unk9c;
    unsigned int unka0;
    unsigned int unka4;
    unsigned int unka8;
    unsigned int unkac;
    unsigned int unkb0;
    unsigned int unkb4;
    struct DrawData* data;
    SkinInstance* skin;
    DrawShader* shader;
// src: XBOX_PDB 0x0043d450
    __declspec(noinline) const NiBound& NiAVObject_GetWorldBound() const
    {
        return worldBound ? *worldBound : ::DAT_011f4288;
    }
};
struct DrawRenderer;
struct DrawData
{
    unsigned int unk0, unk4, unk8;
    unsigned short unkC, flags;
};
struct DrawShader
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void Setup(DrawGeometry*, SkinInstance*, DrawPartition*, unsigned int, void*, unsigned int, void*,
                       const NiBound&);
    virtual void v26();
    virtual void* Draw(DrawGeometry*, DrawPartition*, unsigned int, void*);
    virtual void v28();
    virtual void v29();
    virtual void Begin(void*);
    virtual void State(void*);
    virtual void Alpha(void*);
    virtual void Depth(void*);
    virtual void Blend(void*, bool);
    virtual void End(void*);
    virtual void v36();
    virtual void v37();
    virtual void v38();
    virtual void v39();
    virtual void v40();
    virtual void v41();
    virtual void v42();
    virtual void v43();
    virtual void v44();
    virtual void v45();
    virtual void v46();
    virtual void v47();
    virtual void v48();
    virtual void v49();
    virtual void v50();
    virtual void v51();
    virtual void v52();
    virtual void v53();
    virtual void v54();
    virtual void v55();
    virtual void v56();
    virtual void v57();
    virtual void v58();
    virtual void v59();
    virtual void v60();
    virtual void v61();
    virtual void v62();
    virtual void v63();
    virtual void v64();
    virtual void v65();
    virtual void v66();
    virtual void v67();
    virtual void Reset(void*);
};
struct DrawContext
{
    void ProcessCollector(void*, DrawData*, SkinInstance*, unsigned int, unsigned int, unsigned int);
};
struct DrawRenderer
{
    unsigned int unk000;
    unsigned int unk004;
    unsigned int unk008;
    void* current;
    unsigned int currentIndex;
    unsigned int unk014;
    unsigned int unk018;
    unsigned int unk01c;
    unsigned int unk020;
    unsigned int unk024;
    unsigned int unk028;
    unsigned int unk02c;
    unsigned int unk030;
    unsigned int unk034;
    unsigned int unk038;
    unsigned int unk03c;
    unsigned int unk040;
    unsigned int unk044;
    unsigned int unk048;
    unsigned int unk04c;
    unsigned int unk050;
    unsigned int unk054;
    unsigned int unk058;
    unsigned int unk05c;
    unsigned int unk060;
    unsigned int unk064;
    unsigned int unk068;
    unsigned int unk06c;
    unsigned int unk070;
    unsigned int unk074;
    unsigned int unk078;
    unsigned int unk07c;
    unsigned int unk080;
    unsigned int unk084;
    unsigned int unk088;
    unsigned int unk08c;
    unsigned int unk090;
    unsigned int unk094;
    unsigned int unk098;
    unsigned int unk09c;
    unsigned int unk0a0;
    unsigned int unk0a4;
    unsigned int unk0a8;
    unsigned int unk0ac;
    unsigned int unk0b0;
    unsigned int unk0b4;
    unsigned int unk0b8;
    unsigned int unk0bc;
    unsigned int unk0c0;
    unsigned int unk0c4;
    unsigned int unk0c8;
    unsigned int unk0cc;
    unsigned int unk0d0;
    unsigned int unk0d4;
    unsigned int unk0d8;
    unsigned int unk0dc;
    unsigned int unk0e0;
    unsigned int unk0e4;
    unsigned int unk0e8;
    unsigned int unk0ec;
    unsigned int unk0f0;
    unsigned int unk0f4;
    unsigned int unk0f8;
    unsigned int unk0fc;
    unsigned int unk100;
    unsigned int unk104;
    unsigned int unk108;
    unsigned int unk10c;
    unsigned int unk110;
    unsigned int unk114;
    unsigned int unk118;
    unsigned int unk11c;
    unsigned int unk120;
    unsigned int unk124;
    unsigned int unk128;
    unsigned int unk12c;
    unsigned int unk130;
    unsigned int unk134;
    unsigned int unk138;
    unsigned int unk13c;
    unsigned int unk140;
    unsigned int unk144;
    unsigned int unk148;
    unsigned int unk14c;
    unsigned int unk150;
    unsigned int unk154;
    unsigned int unk158;
    unsigned int unk15c;
    unsigned int unk160;
    unsigned int unk164;
    unsigned int unk168;
    unsigned int unk16c;
    unsigned int unk170;
    unsigned int unk174;
    unsigned int unk178;
    unsigned int unk17c;
    unsigned int unk180;
    unsigned int unk184;
    unsigned int unk188;
    unsigned int unk18c;
    unsigned int unk190;
    unsigned int unk194;
    unsigned int unk198;
    unsigned int unk19c;
    unsigned int unk1a0;
    unsigned int unk1a4;
    unsigned int unk1a8;
    unsigned int unk1ac;
    unsigned int unk1b0;
    unsigned int unk1b4;
    unsigned int unk1b8;
    unsigned int unk1bc;
    unsigned int unk1c0;
    unsigned int unk1c4;
    unsigned int unk1c8;
    unsigned int unk1cc;
    unsigned int unk1d0;
    unsigned int unk1d4;
    unsigned int unk1d8;
    unsigned int unk1dc;
    unsigned int unk1e0;
    unsigned int unk1e4;
    unsigned int unk1e8;
    unsigned int unk1ec;
    unsigned int unk1f0;
    unsigned int unk1f4;
    unsigned int unk1f8;
    unsigned int unk1fc;
    unsigned int unk200;
    unsigned int unk204;
    unsigned int unk208;
    unsigned int unk20c;
    unsigned int unk210;
    unsigned int unk214;
    unsigned int unk218;
    unsigned int unk21c;
    unsigned int unk220;
    unsigned int unk224;
    unsigned int unk228;
    unsigned int unk22c;
    unsigned int unk230;
    unsigned int unk234;
    unsigned int unk238;
    unsigned int unk23c;
    unsigned int unk240;
    unsigned int unk244;
    unsigned int unk248;
    unsigned int unk24c;
    unsigned int unk250;
    unsigned int unk254;
    unsigned int unk258;
    unsigned int unk25c;
    unsigned int unk260;
    unsigned int unk264;
    unsigned int unk268;
    unsigned int unk26c;
    unsigned int unk270;
    unsigned int unk274;
    unsigned int unk278;
    unsigned int unk27c;
    unsigned int unk280;
    unsigned int unk284;
    unsigned int unk288;
    unsigned int unk28c;
    unsigned int unk290;
    unsigned int unk294;
    unsigned int unk298;
    unsigned int unk29c;
    unsigned int unk2a0;
    unsigned int unk2a4;
    unsigned int unk2a8;
    unsigned int unk2ac;
    unsigned int unk2b0;
    unsigned int unk2b4;
    unsigned int unk2b8;
    unsigned int unk2bc;
    unsigned int unk2c0;
    unsigned int unk2c4;
    unsigned int unk2c8;
    unsigned int unk2cc;
    unsigned int unk2d0;
    unsigned int unk2d4;
    unsigned int unk2d8;
    unsigned int unk2dc;
    unsigned int unk2e0;
    unsigned int unk2e4;
    unsigned int unk2e8;
    unsigned int unk2ec;
    unsigned int unk2f0;
    unsigned int unk2f4;
    unsigned int unk2f8;
    unsigned int unk2fc;
    unsigned int unk300;
    unsigned int unk304;
    unsigned int unk308;
    unsigned int unk30c;
    unsigned int unk310;
    unsigned int unk314;
    unsigned int unk318;
    unsigned int unk31c;
    unsigned int unk320;
    unsigned int unk324;
    unsigned int unk328;
    unsigned int unk32c;
    unsigned int unk330;
    unsigned int unk334;
    unsigned int unk338;
    unsigned int unk33c;
    unsigned int unk340;
    unsigned int unk344;
    unsigned int unk348;
    unsigned int unk34c;
    unsigned int unk350;
    unsigned int unk354;
    unsigned int unk358;
    unsigned int unk35c;
    unsigned int unk360;
    unsigned int unk364;
    unsigned int unk368;
    unsigned int unk36c;
    unsigned int unk370;
    unsigned int unk374;
    unsigned int unk378;
    unsigned int unk37c;
    unsigned int unk380;
    unsigned int unk384;
    unsigned int unk388;
    unsigned int unk38c;
    unsigned int unk390;
    unsigned int unk394;
    unsigned int unk398;
    unsigned int unk39c;
    unsigned int unk3a0;
    unsigned int unk3a4;
    unsigned int unk3a8;
    unsigned int unk3ac;
    unsigned int unk3b0;
    unsigned int unk3b4;
    unsigned int unk3b8;
    unsigned int unk3bc;
    unsigned int unk3c0;
    unsigned int unk3c4;
    unsigned int unk3c8;
    unsigned int unk3cc;
    unsigned int unk3d0;
    unsigned int unk3d4;
    unsigned int unk3d8;
    unsigned int unk3dc;
    unsigned int unk3e0;
    unsigned int unk3e4;
    unsigned int unk3e8;
    unsigned int unk3ec;
    unsigned int unk3f0;
    unsigned int unk3f4;
    unsigned int unk3f8;
    unsigned int unk3fc;
    unsigned int unk400;
    unsigned int unk404;
    unsigned int unk408;
    unsigned int unk40c;
    unsigned int unk410;
    unsigned int unk414;
    unsigned int unk418;
    unsigned int unk41c;
    unsigned int unk420;
    unsigned int unk424;
    unsigned int unk428;
    unsigned int unk42c;
    unsigned int unk430;
    unsigned int unk434;
    unsigned int unk438;
    unsigned int unk43c;
    unsigned int unk440;
    unsigned int unk444;
    unsigned int unk448;
    unsigned int unk44c;
    unsigned int unk450;
    unsigned int unk454;
    unsigned int unk458;
    unsigned int unk45c;
    unsigned int unk460;
    unsigned int unk464;
    unsigned int unk468;
    unsigned int unk46c;
    unsigned int unk470;
    unsigned int unk474;
    unsigned int unk478;
    unsigned int unk47c;
    unsigned int unk480;
    unsigned int unk484;
    unsigned int unk488;
    unsigned int unk48c;
    unsigned int unk490;
    unsigned int unk494;
    unsigned int unk498;
    unsigned int unk49c;
    unsigned int unk4a0;
    unsigned int unk4a4;
    unsigned int unk4a8;
    unsigned int unk4ac;
    unsigned int unk4b0;
    unsigned int unk4b4;
    unsigned int unk4b8;
    unsigned int unk4bc;
    unsigned int unk4c0;
    unsigned int unk4c4;
    unsigned int unk4c8;
    unsigned int unk4cc;
    unsigned int unk4d0;
    unsigned int unk4d4;
    unsigned int unk4d8;
    unsigned int unk4dc;
    unsigned int unk4e0;
    unsigned int unk4e4;
    unsigned int unk4e8;
    unsigned int unk4ec;
    unsigned int unk4f0;
    unsigned int unk4f4;
    unsigned int unk4f8;
    unsigned int unk4fc;
    unsigned int unk500;
    unsigned int unk504;
    unsigned int unk508;
    unsigned int unk50c;
    unsigned int unk510;
    unsigned int unk514;
    unsigned int unk518;
    unsigned int unk51c;
    unsigned int unk520;
    unsigned int unk524;
    unsigned int unk528;
    unsigned int unk52c;
    unsigned int unk530;
    unsigned int unk534;
    unsigned int unk538;
    unsigned int unk53c;
    unsigned int unk540;
    unsigned int unk544;
    unsigned int unk548;
    unsigned int unk54c;
    unsigned int unk550;
    unsigned int unk554;
    unsigned int unk558;
    unsigned int unk55c;
    unsigned int unk560;
    unsigned int unk564;
    unsigned int unk568;
    unsigned int unk56c;
    unsigned int unk570;
    unsigned int unk574;
    unsigned int unk578;
    unsigned int unk57c;
    unsigned int unk580;
    unsigned int unk584;
    unsigned int unk588;
    unsigned int unk58c;
    unsigned int unk590;
    unsigned int unk594;
    unsigned int unk598;
    unsigned int unk59c;
    unsigned int unk5a0;
    unsigned int unk5a4;
    unsigned int unk5a8;
    unsigned int unk5ac;
    unsigned int unk5b0;
    unsigned int unk5b4;
    unsigned int unk5b8;
    unsigned int unk5bc;
    unsigned int unk5c0;
    unsigned int unk5c4;
    unsigned int unk5c8;
    unsigned int unk5cc;
    unsigned int unk5d0;
    unsigned int unk5d4;
    unsigned int unk5d8;
    unsigned int unk5dc;
    unsigned int unk5e0;
    unsigned int unk5e4;
    unsigned int unk5e8;
    unsigned int unk5ec;
    unsigned int unk5f0;
    unsigned int unk5f4;
    unsigned int unk5f8;
    unsigned int unk5fc;
    unsigned int unk600;
    unsigned int unk604;
    unsigned int unk608;
    unsigned int unk60c;
    unsigned int unk610;
    unsigned int unk614;
    unsigned int unk618;
    unsigned int unk61c;
    unsigned int unk620;
    unsigned int unk624;
    unsigned int unk628;
    unsigned int unk62c;
    unsigned int unk630;
    unsigned int unk634;
    unsigned int unk638;
    unsigned int unk63c;
    unsigned int unk640;
    unsigned int unk644;
    unsigned int unk648;
    unsigned int unk64c;
    unsigned int unk650;
    unsigned int unk654;
    unsigned int unk658;
    unsigned int unk65c;
    unsigned int unk660;
    unsigned int unk664;
    unsigned int unk668;
    unsigned int unk66c;
    unsigned int unk670;
    unsigned int unk674;
    unsigned int unk678;
    unsigned int unk67c;
    unsigned int unk680;
    unsigned int unk684;
    unsigned int unk688;
    unsigned int unk68c;
    unsigned int unk690;
    unsigned int unk694;
    unsigned int unk698;
    unsigned int unk69c;
    unsigned int unk6a0;
    unsigned int unk6a4;
    unsigned int unk6a8;
    unsigned int unk6ac;
    unsigned int unk6b0;
    unsigned int unk6b4;
    unsigned int unk6b8;
    unsigned int unk6bc;
    unsigned int unk6c0;
    unsigned int unk6c4;
    unsigned int unk6c8;
    unsigned int unk6cc;
    unsigned int unk6d0;
    unsigned int unk6d4;
    unsigned int unk6d8;
    unsigned int unk6dc;
    unsigned int unk6e0;
    unsigned int unk6e4;
    unsigned int unk6e8;
    unsigned int unk6ec;
    unsigned int unk6f0;
    unsigned int unk6f4;
    unsigned int unk6f8;
    unsigned int unk6fc;
    unsigned int unk700;
    unsigned int unk704;
    unsigned int unk708;
    unsigned int unk70c;
    unsigned int unk710;
    unsigned int unk714;
    unsigned int unk718;
    unsigned int unk71c;
    unsigned int unk720;
    unsigned int unk724;
    unsigned int unk728;
    unsigned int unk72c;
    unsigned int unk730;
    unsigned int unk734;
    unsigned int unk738;
    unsigned int unk73c;
    unsigned int unk740;
    unsigned int unk744;
    unsigned int unk748;
    unsigned int unk74c;
    unsigned int unk750;
    unsigned int unk754;
    unsigned int unk758;
    unsigned int unk75c;
    unsigned int unk760;
    unsigned int unk764;
    unsigned int unk768;
    unsigned int unk76c;
    unsigned int unk770;
    unsigned int unk774;
    unsigned int unk778;
    unsigned int unk77c;
    unsigned int unk780;
    unsigned int unk784;
    unsigned int unk788;
    unsigned int unk78c;
    unsigned int unk790;
    unsigned int unk794;
    unsigned int unk798;
    unsigned int unk79c;
    unsigned int unk7a0;
    unsigned int unk7a4;
    unsigned int unk7a8;
    unsigned int unk7ac;
    unsigned int unk7b0;
    unsigned int unk7b4;
    unsigned int unk7b8;
    unsigned int unk7bc;
    unsigned int unk7c0;
    unsigned int unk7c4;
    unsigned int unk7c8;
    unsigned int unk7cc;
    unsigned int unk7d0;
    unsigned int unk7d4;
    unsigned int unk7d8;
    unsigned int unk7dc;
    unsigned int unk7e0;
    unsigned int unk7e4;
    unsigned int unk7e8;
    unsigned int unk7ec;
    unsigned int unk7f0;
    unsigned int unk7f4;
    unsigned int unk7f8;
    unsigned int unk7fc;
    unsigned int unk800;
    unsigned int unk804;
    unsigned int unk808;
    unsigned int unk80c;
    unsigned int unk810;
    unsigned int unk814;
    unsigned int unk818;
    unsigned int unk81c;
    unsigned int unk820;
    unsigned int unk824;
    unsigned int unk828;
    unsigned int unk82c;
    unsigned int unk830;
    unsigned int unk834;
    unsigned int unk838;
    unsigned int unk83c;
    unsigned int unk840;
    unsigned int unk844;
    unsigned int unk848;
    unsigned int unk84c;
    unsigned int unk850;
    unsigned int unk854;
    unsigned int unk858;
    unsigned int unk85c;
    unsigned int unk860;
    unsigned int unk864;
    unsigned int unk868;
    unsigned int unk86c;
    unsigned int unk870;
    unsigned int unk874;
    unsigned int unk878;
    unsigned int unk87c;
    unsigned int unk880;
    unsigned int unk884;
    unsigned int unk888;
    unsigned int unk88c;
    unsigned int unk890;
    unsigned int unk894;
    unsigned int unk898;
    unsigned int unk89c;
    unsigned int unk8a0;
    unsigned int unk8a4;
    unsigned int unk8a8;
    void NiDX9Renderer_Do_DrawPartition(void*, DrawPartition*, DrawData*);
    DrawContext* context;
    void* driver;
    void SetProperties(void* properties)
    {
        current = properties;
        currentIndex = 0;
    }
};
extern DrawRenderer* DAT_011f4748;
extern unsigned int DAT_011f49d8;
inline bool S00b99110_IsExact(void* rtti, SkinInstance* obj)
{
    if (!obj)
        return false;
    return obj->GetType() == rtti;
}
// Sets up the renderer and shader, then iterates skin partitions to draw geometry with optional alpha, depth, and blend state handling.
// @fnv 0x00b99110
// src: XBOX_PDB 0x00b99110
// pdb: BSBatchRenderer::RenderPassImmediately_Skinned | BSBatchRenderer.obj | retail, upstream name already matches, high
// pdb params: apRenderPass, abAlphaTest, abAlphaPass, abGeometryRenderStates
// pdb locals: pgeometry, uiPartitionCount, pkPartitionExtraDataArray, prenderer, bfirstPartition, ppropState, pshader, pgeomData, pkPartitionArray, pkSkinPartition, uipass, pkSkinInstance, pkBuffData, pkDismemberSkinInstance, uiPartition, pkCurrPartition
void __cdecl BSBatchRenderer_RenderPassImmediately_Skinned(BSBatchPass::RenderPass* apRenderPass, bool abAlphaTest, bool abAlphaPass, bool abGeometryRenderStates)
{
    unsigned int passId = apRenderPass->m_usShaderPassType;
    DrawRenderer* renderer = DAT_011f4748;
    DrawGeometry* geometry = reinterpret_cast<DrawGeometry*>(apRenderPass->m_pShaderGeometry);
    SkinInstance* skin = geometry->skin;
    DrawData* data = geometry->data;
    DrawShader* shader = geometry->shader;
    SkinData* skinData = skin->data;
    unsigned int* properties = &geometry->unk9c;
    DrawPartition* partitions = skinData->partitions;
    renderer->SetProperties(properties);
    renderer->context->ProcessCollector(renderer->driver, data, skin, 1, 0, 0);
    unsigned int count = skinData->count;
    PartitionFlags* flags = 0;
    if (S00b99110_IsExact(&DAT_011f49d8, skin))
        flags = skin->flags;
    bool first = true;
    unsigned int i = 0;
    while (i < count)
    {
        if (!flags || flags[i].active)
        {
            DrawPartition* partition = &partitions[i];
            unsigned int vertexData = partition->vertexData;
            const NiBound& worldBound = geometry->NiAVObject_GetWorldBound();
            shader->Setup(geometry, skin, partition, vertexData, properties, 0, &geometry->unk68, worldBound);
            if (first)
            {
                shader->Begin(properties);
                shader->State(properties);
                if (apRenderPass->m_bIsBest && !BSShaderAccumulator_IsShadowPass(passId))
                {
                    if (abAlphaPass)
                        shader->Alpha(properties);
                    if (abAlphaTest && !(passId >= 4 && passId <= 5) && !(passId >= 14 && passId <= 15))
                        shader->Depth(properties);
                }
                else if (BSBatchPass::firstPass)
                {
                    shader->Reset(properties);
                    BSBatchPass::firstPass = false;
                }
                if (abGeometryRenderStates)
                    shader->Blend(properties, apRenderPass->m_bIsBest);
                first = false;
            }
            void* draw = shader->Draw(geometry, partition, vertexData, properties);
            renderer->NiDX9Renderer_Do_DrawPartition(draw, partition, data);
            if (flags)
            {
                for (unsigned int next = i + 1; next < count && !flags[i + 1].continuation;)
                {
                    ++i;
                    ++next;
                    if (flags[i].active)
                    {
                        DrawPartition* p = &partitions[i];
                        unsigned int uiVertexData = p->vertexData;
                        draw = shader->Draw(geometry, p, uiVertexData, properties);
                        if (!draw)
                            return;
                        renderer->NiDX9Renderer_Do_DrawPartition(draw, p, data);
                    }
                }
            }
        }
        ++i;
    }
    geometry->data->flags &= 0xf000;
    shader->End(properties);
}
}  // namespace fnv_00b99110

// @fnv 0x00b99770
// pdb: BSSimpleList<unsigned short>::Insert
template <> void BSSimpleList<unsigned short>::Insert(unsigned short item, int (__cdecl* compare)(unsigned short, unsigned short))
{
    if (!item)
        return;
    if (!m_item || compare(item, m_item) <= 0)
    {
        AddHead(static_cast<const unsigned short&>(item));
        return;
    }
    auto* prev = this;
    while (prev->m_pkNext)
    {
        auto* next = prev->m_pkNext;
        if (!next->m_item)
        {
            next->m_item = item;
            return;
        }
        if (compare(item, next->m_item) <= 0)
            break;
        prev = next;
    }
    prev->m_pkNext = AllocatePassIndex(item, prev->m_pkNext);
}

static BatchPassNode* AcquireBatchNode(BSBatchRenderer__PassList& list)
{
    if (auto* node = static_cast<BatchPassNode*>(list.m_pCachedListItems))
    {
        list.m_pCachedListItems = node->m_pkNext;
        return node;
    }
    NiTPointerAllocator<unsigned> allocator;
    return ::new (allocator.Allocate()) BatchPassNode;
}

// @fnv 0x00b99a90
// pdb: BSBatchRenderer::PassGroup::AddHead
void PassGroup_Layout::AddNode(int bucket, BSBatchPass::RenderPass* pass)
{
    auto& list = kPassLists[bucket];
    auto* node = AcquireBatchNode(list);
    auto* head = static_cast<BatchPassNode*>(list.pHead);
    *node = {head, nullptr, pass};
    if (head)
        head->m_pkPrev = node;
    else
        list.pTail = node;
    list.pHead = node;
    ++list.Allocator.ItemUpdateArray;
    ++ItemUpdateArray;
}

// @fnv 0x00b99b00
// pdb: BSBatchRenderer::PassGroup::AddTail
void PassGroup_Layout::AppendNode(int bucket, BSBatchPass::RenderPass* pass)
{
    auto& list = kPassLists[bucket];
    auto* node = AcquireBatchNode(list);
    auto* tail = static_cast<BatchPassNode*>(list.pTail);
    *node = {nullptr, tail, pass};
    if (tail)
        tail->m_pkNext = node;
    else
        list.pHead = node;
    list.pTail = node;
    ++list.Allocator.ItemUpdateArray;
    ++ItemUpdateArray;
}

int __cdecl CompareShorts(unsigned short a, unsigned short b);

// @fnv 0x00b99c90
void BSBatchRenderer::AddPassToGroup(BSBatchPass::RenderPass* pass, unsigned int passOverride)
{
    if (!pass || !pass->m_pShaderGeometry)
        return;
    const auto& props = pass->m_pShaderGeometry->m_PropertyState.m_aspProps;
    const auto* shader = static_cast<BSShaderProperty*>(props[3]);
    if (!shader)
        return;
    const auto* stencil = static_cast<NiStencilProperty*>(props[4]);
    const bool twoSided = stencil && (stencil->mode & 0xc00) == 0xc00;
    const auto* alpha = static_cast<NiAlphaProperty*>(props[0]);
    bool test = alpha && (alpha->m_uFlags & 0x200) && pass->m_bIsBest;
    if (test && (shader->fAlpha < 1.0f || shader->fFadeAlpha < 1.0f) &&
        !(alpha->m_uFlags & 1) && passOverride != 2)
        test = false;
    // These exceptions use the incoming override, before the fallback to the pass ID.
    if (passOverride == 0xe || passOverride == 0xf || passOverride == 4 || passOverride == 5 || passOverride == 0x23a)
        test = true;
    int bucket = test ? (twoSided ? 2 : 3) : (twoSided ? 1 : 0);
    if (shader->ulFlags[1] & 0x400000)
        bucket = 4;

    const unsigned int key = passOverride ? passOverride : pass->m_usShaderPassType;
    auto& map = RenderPassMap;
    auto* groups = static_cast<PassGroup_Layout*>(pRenderPassA);
    unsigned int index;
    if (!map.GetAt(key, index))
    {
        index = map.m_kItemCount.m_uiCount;
        if (index >= uiRenderPassCount)
            return;
        map.SetAt(key, index);
        ClearPassGroups(&groups[index], 0, false);
    }
    auto& group = groups[index];
    if (!group.ItemUpdateArray)
        kActivePassIndexList.Insert(static_cast<unsigned short>(key), CompareShorts);

    if (pass->m_bIsBest && (key < 0x238 || key > 0x23e))
        group.AddNode(bucket, pass);
    else
        group.AppendNode(bucket, pass);
}

namespace fnv_00b9a5b0 {
struct FUN_00bd9120
{
    int data;
    FUN_00bd9120();
    static void* operator new(size_t n)
    {
        return g_memoryManager.Allocate(n);
    }
    static void operator delete(void* p)
    {
        g_memoryManager.Deallocate(p);
    }
};
struct FUN_00b9a560 : BSBatchRenderer__GeometryGroup
{
    FUN_00b9a560(void*) throw();
    static void* operator new(size_t n)
    {
        return g_memoryManager.Allocate(n);
    }
};

struct AudioTlsState
{
    unsigned int unk000;
    unsigned int unk004;
    unsigned int unk008;
    unsigned int unk00C;
    unsigned int unk010;
    unsigned int unk014;
    unsigned int unk018;
    unsigned int unk01C;
    unsigned int unk020;
    unsigned int unk024;
    unsigned int unk028;
    unsigned int unk02C;
    unsigned int unk030;
    unsigned int unk034;
    unsigned int unk038;
    unsigned int unk03C;
    unsigned int unk040;
    unsigned int unk044;
    unsigned int unk048;
    unsigned int unk04C;
    unsigned int unk050;
    unsigned int unk054;
    unsigned int unk058;
    unsigned int unk05C;
    unsigned int unk060;
    unsigned int unk064;
    unsigned int unk068;
    unsigned int unk06C;
    unsigned int unk070;
    unsigned int unk074;
    unsigned int unk078;
    unsigned int unk07C;
    unsigned int unk080;
    unsigned int unk084;
    unsigned int unk088;
    unsigned int unk08C;
    unsigned int unk090;
    unsigned int unk094;
    unsigned int unk098;
    unsigned int unk09C;
    unsigned int unk0A0;
    unsigned int unk0A4;
    unsigned int unk0A8;
    unsigned int unk0AC;
    unsigned int unk0B0;
    unsigned int unk0B4;
    unsigned int unk0B8;
    unsigned int unk0BC;
    unsigned int unk0C0;
    unsigned int unk0C4;
    unsigned int unk0C8;
    unsigned int unk0CC;
    unsigned int unk0D0;
    unsigned int unk0D4;
    unsigned int unk0D8;
    unsigned int unk0DC;
    unsigned int unk0E0;
    unsigned int unk0E4;
    unsigned int unk0E8;
    unsigned int unk0EC;
    unsigned int unk0F0;
    unsigned int unk0F4;
    unsigned int unk0F8;
    unsigned int unk0FC;
    unsigned int unk100;
    unsigned int unk104;
    unsigned int unk108;
    unsigned int unk10C;
    unsigned int unk110;
    unsigned int unk114;
    unsigned int unk118;
    unsigned int unk11C;
    unsigned int unk120;
    unsigned int unk124;
    unsigned int unk128;
    unsigned int unk12C;
    unsigned int unk130;
    unsigned int unk134;
    unsigned int unk138;
    unsigned int unk13C;
    unsigned int unk140;
    unsigned int unk144;
    unsigned int unk148;
    unsigned int unk14C;
    unsigned int unk150;
    unsigned int unk154;
    unsigned int unk158;
    unsigned int unk15C;
    unsigned int unk160;
    unsigned int unk164;
    unsigned int unk168;
    unsigned int unk16C;
    unsigned int unk170;
    unsigned int unk174;
    unsigned int unk178;
    unsigned int unk17C;
    unsigned int unk180;
    unsigned int unk184;
    unsigned int unk188;
    unsigned int unk18C;
    unsigned int unk190;
    unsigned int unk194;
    unsigned int unk198;
    unsigned int unk19C;
    unsigned int unk1A0;
    unsigned int unk1A4;
    unsigned int unk1A8;
    unsigned int unk1AC;
    unsigned int unk1B0;
    unsigned int unk1B4;
    unsigned int unk1B8;
    unsigned int unk1BC;
    unsigned int unk1C0;
    unsigned int unk1C4;
    unsigned int unk1C8;
    unsigned int unk1CC;
    unsigned int unk1D0;
    unsigned int unk1D4;
    unsigned int unk1D8;
    unsigned int unk1DC;
    unsigned int unk1E0;
    unsigned int unk1E4;
    unsigned int unk1E8;
    unsigned int unk1EC;
    unsigned int unk1F0;
    unsigned int unk1F4;
    unsigned int unk1F8;
    unsigned int unk1FC;
    unsigned int unk200;
    unsigned int unk204;
    unsigned int unk208;
    unsigned int unk20C;
    unsigned int unk210;
    unsigned int unk214;
    unsigned int unk218;
    unsigned int unk21C;
    unsigned int unk220;
    unsigned int unk224;
    unsigned int unk228;
    unsigned int unk22C;
    unsigned int unk230;
    unsigned int unk234;
    unsigned int unk238;
    unsigned int unk23C;
    unsigned int unk240;
    unsigned int unk244;
    unsigned int unk248;
    unsigned int unk24C;
    unsigned int unk250;
    unsigned int unk254;
    unsigned int unk258;
    unsigned int unk25C;
    unsigned int unk260;
    unsigned int unk264;
    unsigned int unk268;
    unsigned int unk26C;
    unsigned int unk270;
    unsigned int unk274;
    unsigned int unk278;
    unsigned int unk27C;
    unsigned int unk280;
    unsigned int unk284;
    unsigned int unk288;
    unsigned int unk28C;
    unsigned int unk290;
    unsigned int unk294;
    unsigned int unk298;
    unsigned int unk29C;
    unsigned int unk2A0;
    unsigned int unk2A4;
    unsigned int unk2A8;
    unsigned int unk2AC;
    unsigned int unk2B0;
    unsigned int context;
};
extern __declspec(thread) AudioTlsState DAT_01272000;
struct MemGuard
{
    unsigned int oldContext;
    MemGuard(unsigned int value)
    {
        oldContext = DAT_01272000.context;
        DAT_01272000.context = value;
    }
    ~MemGuard()
    {
        DAT_01272000.context = oldContext;
    }
};


// Allocates the pass collection and initializes group and alpha entries according to mode; modes 99 and 101 initialize both alpha lists.
}  // namespace fnv_00b9a5b0

// @fnv 0x00b9a5b0
// pdb: BSBatchRenderer::BSBatchRenderer | BSBatchRenderer.obj | retail, upstream name already matches, high
// pdb params: auiPassCount, aeBatchRendererCreationType
// pdb locals: tempMemContext
BSBatchRenderer::BSBatchRenderer(unsigned int auiPassCount, int aeBatchRendererCreationType) : RenderPassMap(37)
{
    fnv_00b9a5b0::MemGuard context(0x26);
    pInstanceRenderer = reinterpret_cast<BSBatchRenderer__RenderContext*>(new fnv_00b9a5b0::FUN_00bd9120);
    pRenderPassA = new fnv_00b9a5b0::RenderPassListCollection[auiPassCount];
    uiRenderPassCount = auiPassCount;
    iGroupingAlphas = 0;
    ClearAllGroups(0);
    switch (aeBatchRendererCreationType)
    {
    case 99:
        pGeometryGroupsA[0] = new fnv_00b9a5b0::FUN_00b9a560((void*)0x2f7);
        pGeometryGroupsA[1] = new fnv_00b9a5b0::FUN_00b9a560((void*)0x2f7);
        pGeometryGroupsA[2] = new fnv_00b9a5b0::FUN_00b9a560((void*)0x2f7);
        pGeometryGroupsA[3] = new fnv_00b9a5b0::FUN_00b9a560((void*)0x2f7);
        pGeometryGroupsA[4] = new fnv_00b9a5b0::FUN_00b9a560((void*)0x2f7);
        pGeometryGroupsA[5] = new fnv_00b9a5b0::FUN_00b9a560((void*)0x2f7);
        pGeometryGroupsA[6] = new fnv_00b9a5b0::FUN_00b9a560((void*)6);
        pGeometryGroupsA[7] = new fnv_00b9a5b0::FUN_00b9a560((void*)1);
        pGeometryGroupsA[8] = new fnv_00b9a5b0::FUN_00b9a560((void*)4);
        pGeometryGroupsA[9] = new fnv_00b9a5b0::FUN_00b9a560((void*)0x2f7);
        pGeometryGroupsA[10] = new fnv_00b9a5b0::FUN_00b9a560((void*)0x2f7);
        pGeometryGroupsA[11] = new fnv_00b9a5b0::FUN_00b9a560((void*)6);
        pGeometryGroupsA[12] = new fnv_00b9a5b0::FUN_00b9a560((void*)4);
        pAlphaGroupA[0] = new fnv_00b9a5b0::FUN_00b9a560((void*)0x2f7);
        pAlphaGroupA[1] = new fnv_00b9a5b0::FUN_00b9a560((void*)0x2f7);
        pAlphaGroupA[0]->m_ucEntryType |= 1;
        pAlphaGroupA[1]->m_ucEntryType |= 1;
        AlphaGroupList[0].FUN_00b71300();
        AlphaGroupList[1].FUN_00b71300();
        break;
    case 100:
        pGeometryGroupsA[0] = 0;
        pGeometryGroupsA[1] = 0;
        pGeometryGroupsA[2] = 0;
        pGeometryGroupsA[3] = 0;
        pGeometryGroupsA[4] = 0;
        pGeometryGroupsA[5] = 0;
        pGeometryGroupsA[6] = 0;
        pGeometryGroupsA[7] = 0;
        pGeometryGroupsA[8] = 0;
        pGeometryGroupsA[9] = 0;
        pGeometryGroupsA[10] = 0;
        pGeometryGroupsA[11] = 0;
        pGeometryGroupsA[12] = 0;
        pAlphaGroupA[0] = 0;
        pAlphaGroupA[1] = 0;
        break;
    case 101:
        pGeometryGroupsA[0] = 0;
        pGeometryGroupsA[1] = 0;
        pGeometryGroupsA[2] = 0;
        pGeometryGroupsA[3] = 0;
        pGeometryGroupsA[4] = 0;
        pGeometryGroupsA[5] = 0;
        pGeometryGroupsA[6] = 0;
        pGeometryGroupsA[7] = 0;
        pGeometryGroupsA[8] = 0;
        pGeometryGroupsA[9] = new fnv_00b9a5b0::FUN_00b9a560((void*)0x2f7);
        pGeometryGroupsA[10] = 0;
        pGeometryGroupsA[11] = 0;
        pGeometryGroupsA[12] = 0;
        pAlphaGroupA[0] = new fnv_00b9a5b0::FUN_00b9a560((void*)0x2f7);
        pAlphaGroupA[1] = new fnv_00b9a5b0::FUN_00b9a560((void*)0x2f7);
        pAlphaGroupA[0]->m_ucEntryType |= 1;
        pAlphaGroupA[1]->m_ucEntryType |= 1;
        AlphaGroupList[0].FUN_00b71300();
        AlphaGroupList[1].FUN_00b71300();
        break;
    }
}


extern bool DAT_011f94a6;
extern "C" BSShaderAccumulator* DAT_011f95ec;

// @fnv 0x00b99e20
// pdb: BSBatchRenderer::RenderBatches
void BSBatchRenderer::RenderBatches(unsigned int firstPass, unsigned int lastPass, bool alphaPass)
{
    if (!firstPass)
    {
        firstPass = 1;
        lastPass = 0x2f1;
    }
    if (DAT_011f94a6)
        Lighting30Shader::InvalidateShaderConstants();

    auto& map = RenderPassMap;
    auto* groups = static_cast<PassGroup_Layout*>(pRenderPassA);
    for (auto* entry = &kActivePassIndexList; entry; entry = entry->m_pkNext)
    {
        const unsigned int id = entry->m_item;
        if (id < firstPass || id > lastPass)
            continue;
        unsigned int index;
        if (!map.GetAt(id, index))
            continue;

        auto& group = groups[index];
        if (BSShaderAccumulator_IsShadowPass(id) &&
            (DAT_011f95ec->bWaterReflection || DAT_011f95ec->bWaterRefraction))
        {
            ClearPassGroups(&group, 0, false);
            continue;
        }

        for (int bucket = 0; bucket < 5; ++bucket)
        {
            auto& list = group.kPassLists[bucket];
            if (!list.pHead)
                continue;
            const bool alphaTest = bucket >= 2;
            BSRenderState_SetCullMode(bucket == 1 || bucket == 2 ? 3 : 1);
            BSRenderState_SetRenderState(15, alphaTest, alphaTest);
            if (DAT_011f9421)
                fnv_00b98540::BSRenderState_SetAlphaToCoverageEnable(bucket == 2 || bucket == 3, 1);

            auto* node = static_cast<BatchPassNode*>(list.pHead);
            while (node)
            {
                auto* pass = node->m_element;
                node = node->m_pkNext;
                BSBatchRenderer_RenderPassImmediately(pass, id, alphaTest, alphaPass, false);
            }

            // At 0x00b99ff4 the PC releases the coverage lock, then issues an
            // unconditional second disable before dropping cull and alpha locks.
            if (DAT_011f9421)
            {
                --DAT_011ff9d8[20];
                fnv_00b98540::BSRenderState_SetAlphaToCoverageEnable(false, 0);
            }
            fnv_00b98540::BSRenderState_SetAlphaToCoverageEnable(false, 0);
            if (DAT_011ff9d8[19])
                --DAT_011ff9d8[19];
            if (DAT_011ff9d8[4])
                --DAT_011ff9d8[4];
        }
        ClearPassGroups(&group, 0, false);
    }

    BSRenderState_SetCullMode(1);
    BSRenderState_SetRenderState(15, 0, 0);
    BSBatchRenderer_EndPass();
}

struct BatchPass
{
    int unk00;
    unsigned short unk04;
    unsigned char unk06;
    bool kind;
};
struct BatchLink
{
    BatchLink* next;
    BatchLink* prev;
    BatchPass* pass;
};
struct BatchQueue
{
    int unk00;
    BatchLink* head;
    BatchLink* tail;
    BatchLink* freeHead;
    unsigned count;
    bool IsEmpty() const
    {
        return head == 0;
    }
    BatchPass* const& GetHead() const
    {
        return head->pass;
    }
    void RemoveHead()
    {
        if (head)
        {
            if (head == tail)
                tail = 0;
            BatchLink* next = 0;
            if (head->next)
            {
                next = head->next;
                next->prev = 0;
            }
            if (freeHead)
                freeHead->prev = head;
            head->next = freeHead;
            freeHead = head;
            --count;
            head = next;
        }
    }
};
struct BatchGroup
{
    BatchQueue queues[5];
    unsigned count;
};
extern bool DAT_011f9421;
extern int DAT_011ffa24, DAT_011ff9e8, DAT_011ffa28;
void BSRenderState_SetCullMode(int, int);
void BSRenderState_SetAlphaTestEnable(int, int);
int BSRenderState_SetAlphaToCoverageEnable(int, int);
void BSBatchRenderer_RenderPassImmediately(void*, unsigned int, bool, int, int);
// Processes a batch queue by applying state, rendering passes, and removing them until a kind change or empty queue is reached.
// @fnv 0x00b9a120
// src: COMMUNITY 0x00b9a120
// pdb: BSBatchRenderer::RenderNextRenderPass | BSBatchRenderer.obj | retail, upstream name already matches, high
// pdb params: auiPass, aiBucket, abFirstPass, abAlphaPass
// pdb locals: bret, balphaTest, uiindex, bdone, bsavedfirstpass, prenderpass
bool __fastcall BSBatchRenderer_RenderNextRenderPass(BSBatchRenderer* pThis, int, unsigned& key, int& bucket, bool& kind, int flags)
{
    unsigned index = 0;
    pThis->RenderPassMap.GetAt(key, index);
    bool first = static_cast<BatchGroup*>(pThis->pRenderPassA)[index].queues[bucket].head->pass->kind;
    bool alpha = false;

    if (bucket == 0)
    {
        BSRenderState_SetCullMode(1, 0);
        BSRenderState_SetAlphaTestEnable(0, 1);
        BSRenderState_SetAlphaToCoverageEnable(0, 1);
    }
    if (bucket == 1)
    {
        BSRenderState_SetCullMode(3, 1);
        BSRenderState_SetAlphaTestEnable(0, 1);
        BSRenderState_SetAlphaToCoverageEnable(0, 1);
    }
    if (bucket == 2)
    {
        BSRenderState_SetCullMode(3, 1);
        BSRenderState_SetAlphaTestEnable(1, 1);
        alpha = true;
        if (DAT_011f9421)
            BSRenderState_SetAlphaToCoverageEnable(1, 1);
    }
    if (bucket == 3)
    {
        BSRenderState_SetCullMode(1, 1);
        BSRenderState_SetAlphaTestEnable(1, 1);
        alpha = true;
        if (DAT_011f9421)
            BSRenderState_SetAlphaToCoverageEnable(1, 1);
    }
    if (bucket == 4)
    {
        BSRenderState_SetCullMode(1, 1);
        BSRenderState_SetAlphaTestEnable(1, 1);
        alpha = true;
        if (DAT_011f9421)
            BSRenderState_SetAlphaToCoverageEnable(0, 1);
    }

    BatchPass* pass = static_cast<BatchGroup*>(pThis->pRenderPassA)[index].queues[bucket].GetHead();
    bool found = false;
    while (pass)
    {
        if (pass->kind != first)
        {
            kind = pass->kind;
            found = true;
            break;
        }
        BSBatchRenderer_RenderPassImmediately(pass, key, alpha, flags, 0);
        BatchGroup& group = static_cast<BatchGroup*>(pThis->pRenderPassA)[index];
        group.queues[bucket].RemoveHead();
        --group.count;
        BatchGroup& current = static_cast<BatchGroup*>(pThis->pRenderPassA)[index];
        if (current.queues[bucket].IsEmpty())
            break;
        pass = static_cast<BatchGroup*>(pThis->pRenderPassA)[index].queues[bucket].GetHead();
    }

    if (DAT_011ffa24)
        --DAT_011ffa24;
    if (DAT_011ff9e8)
        --DAT_011ff9e8;
    if (DAT_011f9421)
    {
        --DAT_011ffa28;
        BSRenderState_SetAlphaToCoverageEnable(0, 0);
    }
    BSRenderState_SetAlphaToCoverageEnable(0, 0);
    bool result = true;
    if (!found)
        result = pThis->FindPassBucket(key, bucket, kind);
    return result;
}

#include "bsbatchrenderer_visibility.inl"
