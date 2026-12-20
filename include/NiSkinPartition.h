#pragma once

#include "NiObject.h"
#include <cstddef>

// pdb: class NiSkinPartition, size 0x10, bases: NiObject, 2 members
class NiSkinPartition : public NiObject
{
public:
    class Partition
    {
    public:
        virtual ~Partition();
        unsigned short* m_pusBones; // src: XBOX_RETAIL_PDB +0x4 (old: m_pusBonePalette)
        float* m_pfWeights; // src: XBOX_RETAIL_PDB +0x8 (old: m_pfVertexWeights)
        unsigned short* m_pusVertexMap; // src: XBOX_RETAIL_PDB +0xc (old: m_pusSourceVertexIndices)
        unsigned char* m_pucBonePalette; // src: XBOX_RETAIL_PDB +0x10 (old: m_pucBoneIndices)
        unsigned short* m_pusTriList;
        unsigned short* m_pusStripLengths;
        unsigned short m_usVertices;
        unsigned short m_usTriangles;
        unsigned short m_usBones; // src: XBOX_RETAIL_PDB +0x20 (old: m_usBoneCount)
        unsigned short m_usStrips;
        unsigned short m_usBonesPerVertex; // src: XBOX_RETAIL_PDB +0x24 (old: m_usWeightsPerVertex)
        void* m_pkBuffData; // src: XBOX_RETAIL_PDB +0x28 (old: m_pkGeometryRendererData)

        unsigned int GetStripLengthSum();
    };

    // PC 0xa83c30/0xa83ce0 stream the count and then iterate this array.
    unsigned int m_uiPartitions;
    Partition* m_pkPartitions;
};

#if !defined(_WIN64)
static_assert(sizeof(NiSkinPartition) == 0x10 && sizeof(NiSkinPartition::Partition) == 0x2c);
static_assert(offsetof(NiSkinPartition, m_uiPartitions) == 8 && offsetof(NiSkinPartition, m_pkPartitions) == 0xc);
#endif
