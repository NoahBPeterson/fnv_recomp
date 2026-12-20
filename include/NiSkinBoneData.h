#pragma once

#include "NiSphere.h"
#include "NiTransform.h"
#include <cstddef>

// Retain the existing stream and bound-builder interfaces, but give the
// comparison and the stream the same transform storage.
struct SkinTransform
{
    NiTransform value;
    void SaveBinary(NiStream& stream);
};

struct SkinBoneVertData
{
    unsigned short m_usBoneIndex;
    float m_fWeight;
};

struct SkinBoneData
{
    SkinTransform m_kSkinToBoneTransform;
    NiSphere m_kBound;
    SkinBoneVertData* m_pkVertexWeights;
    unsigned short m_usVertexWeightCount;
};

// Discard the CPU weight arrays without invalidating the bind poses or counts.
void FreeSkinVertexWeights(SkinBoneData* bones, unsigned count);

#if defined(_M_IX86)
static_assert(sizeof(SkinTransform) == 0x34 && offsetof(SkinTransform, value) == 0,
              "PC skin transform layout");
static_assert(sizeof(SkinBoneVertData) == 8 && offsetof(SkinBoneVertData, m_fWeight) == 4,
              "PC vertex weight layout");
static_assert(sizeof(SkinBoneData) == 0x4c && offsetof(SkinBoneData, m_kBound) == 0x34 &&
              offsetof(SkinBoneData, m_pkVertexWeights) == 0x44 &&
              offsetof(SkinBoneData, m_usVertexWeightCount) == 0x48, "PC skin bone layout");
#endif

// 00a84d70, after the base-object and root-transform checks. The PC
// loops use the counts, never pointer identity or structure padding.
inline bool EqualSkinBones(const SkinBoneData* left, const SkinBoneData* right, unsigned count)
{
    for (unsigned i = 0; i < count; ++i) {
        const auto& a = left[i];
        const auto& b = right[i];
        if (a.m_kSkinToBoneTransform.value != b.m_kSkinToBoneTransform.value)
            return false;
        const auto& x = a.m_kBound;
        const auto& y = b.m_kBound;
        if (!(x == y))
            return false;
        if (a.m_usVertexWeightCount != b.m_usVertexWeightCount)
            return false;
        for (unsigned j = 0; j < a.m_usVertexWeightCount; ++j) {
            const auto& u = a.m_pkVertexWeights[j];
            const auto& v = b.m_pkVertexWeights[j];
            if (u.m_usBoneIndex != v.m_usBoneIndex || u.m_fWeight != v.m_fWeight)
                return false;
        }
    }
    return true;
}
