#ifndef BSBATCHRENDERER_PRIVATE_H
#define BSBATCHRENDERER_PRIVATE_H

#include "bsbatchrenderer_types_BSBatchRenderer.h"
#include "../../include/BSBatchPassList.h"
class BSBatchRenderer__ActivePassList
{
  public:
    unsigned short item;
    BSBatchRenderer__ActivePassList* next;
    __forceinline BSBatchRenderer__ActivePassList* GetHead()
    {
        if (next || item)
            return this;
        return 0;
    }
    void FUN_00b99730();
};
__forceinline int BSBatchRenderer_Max(int a, int b)
{
    return a > b ? a : b;
}
#include "MemoryManager.h"
extern MemoryManager g_memoryManager;
#pragma pack(push, 4)
struct BSBatchRenderer__PassGroup
{
    BSBatchRenderer__PassBucketEntry buckets[5];
    unsigned int padding;
};
struct BSBatchRenderer__RenderPassInfo
{
    unsigned char padding[7];
    bool bAlpha;
};
struct BSBatchRenderer__RenderPass
{
    unsigned char padding[8];
    BSBatchRenderer__RenderPassInfo* pInfo;
};
class BSBatchRenderer__GeometryGroup
{
  public:
    unsigned char m_ucEntryType;
    unsigned char padding1;
    unsigned short m_usPassCountLocal;
    unsigned int auiGroupKey;
    BSBatchRenderer* m_pGroupRenderer;
    BSBatchRenderer__PassList PassTextureSlotCollection;
    float m_fProjectionDepth;
    void ClearPassTextureSlots();
    ~BSBatchRenderer__GeometryGroup();
};
#pragma pack(pop)

void __cdecl ClearPassList(BSBatchRenderer__PassList* list, int alphaPass);
void __cdecl BSBatchRenderer_RenderPassImmediately(BSBatchPass::RenderPass* pass, unsigned int id, bool alphaTest,
                                                  bool alphaPass, bool geometryStates);

#ifndef _WIN64   // a 32-bit layout (4-byte pointers): checked on 32-bit builds
FNV_STATIC_ASSERT(sizeof(BSBatchRenderer__PassGroup) == 104);
#endif
FNV_STATIC_ASSERT(sizeof(BSBatchRenderer__RenderPassInfo) == 8);
#ifndef _WIN64   // a 32-bit layout (4-byte pointers): checked on 32-bit builds
FNV_STATIC_ASSERT(sizeof(BSBatchRenderer__RenderPass) == 12);
FNV_STATIC_ASSERT(sizeof(BSBatchRenderer__GeometryGroup) == 36);
#endif
#endif
