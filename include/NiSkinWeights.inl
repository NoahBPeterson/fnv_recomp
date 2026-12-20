// The renderer drops bone weights separately from the skin and its bone array.
#include "NiSkinData.h"
#include "NiSkinBoneData.h"
#include "MemoryManagerGlobals.h"
#include "NiLayoutCheck.h"

FNV_NI_LAYOUT_CHECK(NiSkinData_bones, offsetof(NiSkinData, m_pBoneData), 0x40, 0x50);
FNV_NI_LAYOUT_CHECK(NiSkinData_boneCount, offsetof(NiSkinData, m_uiBoneCount), 0x44, 0x58);
FNV_NI_LAYOUT_CHECK(NiSkinBone_weights, offsetof(SkinBoneData, m_pkVertexWeights), 0x44, 0x48);
FNV_NI_LAYOUT_CHECK(NiSkinBone_size, sizeof(SkinBoneData), 0x4c, 0x58);

// @fnv 0x00a84ca0
void NiSkinData::FreeBoneVertData()
{
    if (m_pBoneData)
        FreeSkinVertexWeights(m_pBoneData, m_uiBoneCount);
}

void FreeSkinVertexWeights(SkinBoneData* bones, unsigned count)
{
    if (!bones)
        return;
    for (unsigned i = 0; i < count; ++i)
    {
        g_memoryManager.Deallocate(bones[i].m_pkVertexWeights);
        bones[i].m_pkVertexWeights = nullptr;
    }
}
