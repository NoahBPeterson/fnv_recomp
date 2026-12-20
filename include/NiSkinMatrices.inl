// CPU part of NiDX9Renderer::CalculateBoneMatrices. The renderer owns
// the cache key and scale notification; the scene test exercises this
// same path with actual Gamebryo skin data, nodes and bind poses.
#include "NiSkinMatrices.h"
#include "fnv_native_allocator.h"
#include "NiSkinData.h"
#include "NiSkinInstance.h"
#include "NiSkinBoneData.h"
#include "NiCameraOrigin.h"

void* __cdecl NiAlignedAlloc(unsigned int count, unsigned int align);

// @fnv 0x00aa1110
void __cdecl _NiAlignedFree(void* pvMem)
{
    if (pvMem)
        FnvMemory::Free(pvMem);
}

// PC E6FE9C: a register is four floats. Never shrink on a switch from
// four to three rows; the renderer releases the backing on purge.
static void ReserveBoneMatrices(void*& buffer, unsigned& capacity, unsigned bones, unsigned rows)
{
    const unsigned bytes = (bones * rows) << 4;
    if (bytes > capacity) {
        _NiAlignedFree(buffer);
        buffer = NiAlignedAlloc(bytes, 16);
        capacity = bytes;
    }
}

static void WriteThreeRows(float* out, const NiTransform& world, const NiPoint3& translation, float scale)
{
    for (unsigned r = 0; r < 3; ++r) {
        for (unsigned c = 0; c < 3; ++c)
            out[r * 4 + c] = world.m_Rotate.m_pEntry[r][c] * scale;
        out[r * 4 + 3] = translation.components[r] - DAT_011f474c.components[r];
    }
}

// @fnv 0x00e6b8f0 - the caller initializes row four's zero entries.
void BuildWorldToSkinTransform(float* out, const NiTransform& world, const NiPoint3& translation, float scale)
{
    WriteThreeRows(out, world, translation, scale);
    out[15] = 1.0f;
}

bool FnvSkin::MatricesCurrent(const NiSkinInstance& skin, unsigned frame, unsigned rows)
{
    return static_cast<unsigned>(skin.m_iFrameID) == frame && skin.m_uiRegisterRows == rows;
}

// E6FF62..E6FF90 and E6FFDE..E70003 perform both tests, in this
// order. Preserve the PC condition, including its unusual conjunction.
static bool ReportsNonUnitScale(float scale)
{
    return scale < 0.99f && scale > 1.01f;
}

bool FnvSkin::UpdateMatrices(NiSkinInstance& skin, const NiTransform& world, unsigned frame,
                             bool transpose, unsigned rows, bool palettized)
{
    skin.m_iFrameID = static_cast<int>(frame);
    auto* data = static_cast<NiSkinData*>(skin.m_pSkinData.m_pObject);
    const unsigned count = data->m_uiBoneCount;
    if (rows == 3)
        transpose = true;
    ReserveBoneMatrices(skin.m_pBoneMatrices, skin.m_uiBoneMatrixBytes, count, rows);
    skin.m_uiCachedBones = count;
    skin.m_uiRegisterRows = rows;
    auto* output = static_cast<float*>(skin.m_pBoneMatrices);

    if (rows == 4) {
        for (unsigned i = 0; i < count; ++i) {
            auto* m = output + i * 16;
            if (transpose)
                m[12] = m[13] = m[14] = 0.0f;
            else
                m[3] = m[7] = m[11] = 0.0f;
            m[15] = 1.0f;
        }
    }

    NiTransform inverse;
    static_cast<NiAVObject*>(skin.m_pRootParent)->m_kWorld.CalculateInverse(inverse);
    const auto skinFromWorld = data->m_kSkinTransform * inverse;
    const auto worldFromSkin = world * skinFromWorld;
    bool scaled = ReportsNonUnitScale(skinFromWorld.m_fScale);
    for (unsigned i = 0; i < count; ++i) {
        const auto& boneWorld = static_cast<NiAVObject*>(skin.m_ppBones[i])->m_kWorld;
        auto matrix = boneWorld * data->m_pBoneData[i].m_kSkinToBoneTransform.value;
        if (ReportsNonUnitScale(boneWorld.m_fScale))
            scaled = true;
        if (!palettized)
            matrix = worldFromSkin * matrix;
        if (rows != 4)
            WriteThreeRows(output + 12 * i, matrix, matrix.m_Translate, matrix.m_fScale);
        else if (transpose)
            BuildWorldToSkinTransform(output + 16 * i, matrix, matrix.m_Translate, matrix.m_fScale);
        else
            BuildTransformMatrix(output + 16 * i, matrix.m_Rotate, matrix.m_Translate, matrix.m_fScale);
    }
    return scaled;
}
