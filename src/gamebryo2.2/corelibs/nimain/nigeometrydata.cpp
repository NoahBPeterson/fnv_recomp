// Gamebryo 2.2 NiGeometryData. The game and scene checks share the actual mesh definitions.
#include "NiMeshData.inl"
#include "NiMeshStream.inl"
#include "NiMeshEquality.inl"
#include "NiGeometryIterators.inl"
#include "NiMeshRTTI.inl"
#include "NiMeshStorage.inl"
#include "NiMeshViewers.inl"
#include "MemoryHeap.h"

#pragma optimize("", off)
// @fnv 0x004410f0
void NiGeometryData::SetCompressFlags(unsigned char ucCompressFlags)
{
    m_ucCompressFlags = ucCompressFlags;
}
#pragma optimize("", on)

inline void* operator new[](size_t uiSize, MemoryManager& memoryManager)
{
    return memoryManager.Allocate(uiSize);
}

struct FUN_00a67000_shell
{
    char pad[0x24];
    void* m_pvBuf;
    void FreeBuffer();
};
// @fnv 0x00a67000
void FUN_00a67000_shell::FreeBuffer()
{
    if (m_pvBuf)
    {
        g_memoryManager.Deallocate(m_pvBuf);
        m_pvBuf = 0;
    }
}

struct NiGeometryData_shell
{
    void* m_ppVirtualMethodTable;
    unsigned short m_usVertices;
    unsigned short m_usTrianglePoints;
    NiPoint3* m_pkVertex;
    NiPoint3* m_pkNormal;
    NiColorA* m_pkColor;
    NiPoint2* m_pkTexture;
    void NiGeometryData_ReplaceData(unsigned short usVertices, NiPoint3* pkVertex, NiPoint3* pkNormal, NiColorA* pkColor,
                      NiPoint2* pkTexture, unsigned short usNumTextureSets, unsigned short eNBTMethod);
};

// Stores vertex count, vertex/normal/color/texture pointers, and packs texture-set count and NBT method into the flags field.
// @fnv 0x00a66bb0
// src: XBOX_PDB 0x00a66bb0
// pdb: NiGeometryData::ReplaceData | NiGeometryData.obj | debug, upstream name already matches, high
// pdb params: usVertices, pkVertex, pkNormal, pkColor, pkTexture, usNumTextureSets, eNBTMethod
void NiGeometryData_shell::NiGeometryData_ReplaceData(unsigned short usVertices, NiPoint3* pkVertex, NiPoint3* pkNormal,
                                        NiColorA* pkColor, NiPoint2* pkTexture, unsigned short usNumTextureSets,
                                        unsigned short eNBTMethod)
{
    *(unsigned short*)((char*)this + 8) = usVertices;
    *(NiPoint3**)((char*)this + 0x20) = pkVertex;
    *(NiPoint3**)((char*)this + 0x24) = pkNormal;
    *(NiColorA**)((char*)this + 0x28) = pkColor;
    *(NiPoint2**)((char*)this + 0x2c) = pkTexture;
    *(unsigned short*)((char*)this + 0xc) =
        (*(unsigned short*)((char*)this + 0xc) & 0xFFE) | ((usNumTextureSets & 1)) | eNBTMethod;
}

static __declspec(noinline) int CompareFloats(const float* pA, const float* pB, unsigned int ItemUpdateArray)
{
    for (unsigned int i = 0; i < ItemUpdateArray; i++)
    {
        if (pA[i] < pB[i])
            return -1;
        if (pA[i] > pB[i])
            return 1;
    }
    return 0;
}

struct NiGeometryDataCmp
{
    void* m_ppVirtualMethodTable;
    int unk04;
    unsigned short m_usVertices;
    unsigned short m_usGeometryFlags;
    unsigned short m_usTrianglePoints;
    unsigned short m_usDirtyFlags;
    float m_kBound0;
    float m_kBound1;
    float m_kBound2;
    float m_kBound3;
    float* m_pkVertex;
    float* m_pkNormal;
    float* m_pkColor;
    float* m_pkTexture;
    int NiGeometryData_VertexCompare(unsigned short v0, unsigned short v1, unsigned int mask);
};

// Compares vertex, normal, color and texture data of two vertices selected by usA/usB according to uiFlags, returning -1, 1 or 0.
// @fnv 0x00a66db0
// src: XBOX_RETAIL_PDB 0x00a66db0
// pdb: NiGeometryData::VertexCompare | NiGeometryData.obj | retail, call graph, high
// pdb params: v0, v1, mask
// pdb locals: pkNormal, pkVertex, pkTexture, pkColor, iCmp, usOffset, usVertices, usTextureSets, usSet
int NiGeometryDataCmp::NiGeometryData_VertexCompare(unsigned short v0, unsigned short v1, unsigned int mask)
{
    float* pkVertex;
    pkVertex = m_pkVertex;
    if (mask & 1)
    {
        const float* pB;
        pB = pkVertex + v1 * 3;
        const float* pA = pkVertex + v0 * 3;
        for (unsigned int i = 0; i < 3; i++)
        {
            if (pA[i] < pB[i])
                return -1;
            if (pA[i] > pB[i])
                return 1;
        }
    }
    float* pkNormal = m_pkNormal;
    if (pkNormal && (mask & 2))
    {
        int iCompareResult;
        iCompareResult = CompareFloats(pkNormal + v0 * 3, pkNormal + v1 * 3, 3);
        if (iCompareResult)
            return iCompareResult;
    }
    float* pkColor = m_pkColor;
    if (pkColor && (mask & 4))
    {
        int iCompareResult = CompareFloats(pkColor + v0 * 4, pkColor + v1 * 4, 4);
        if (iCompareResult)
            return iCompareResult;
    }
    float* pkTexture;
    pkTexture = m_pkTexture;
    if (pkTexture && (mask & 8))
    {
        unsigned int uiStride = m_usVertices;
        unsigned short usBaseIndex = 0;
        unsigned short usTextureSets;
        usTextureSets = m_usTrianglePoints & 1;
        for (unsigned short usSet = 0; usSet < usTextureSets; usSet++)
        {
            const float* pB = pkTexture + (v1 + usBaseIndex) * 2;
            const float* pA = pkTexture + (v0 + usBaseIndex) * 2;
            for (unsigned int i = 0; i < 2; i++)
            {
                if (pA[i] < pB[i])
                    return -1;
                if (pA[i] > pB[i])
                    return 1;
            }
            usBaseIndex += uiStride;
        }
    }
    return 0;
}

void* _NiMalloc_00aa1070(unsigned int uiSize);

class FUN_00a68820_cls
{
  public:
    unsigned int unk00;
    unsigned int unk04;
    unsigned short m_08;

    void NiGeometryData_IndexQSort(unsigned short* pusIndex, unsigned int mask, unsigned int l, int r);
    void NiGeometryData_IndexSort(unsigned short** pusIndex0, unsigned short** pusIndex1, unsigned int mask);
};

// @fnv 0x00a68820
// src: XBOX_RETAIL_PDB 0x00a68820
// pdb: NiGeometryData::IndexSort | NiGeometryData.obj | retail, object-file gap fill, high
// pdb params: pusIndex0, pusIndex1, mask
// pdb locals: i, usVertices
void FUN_00a68820_cls::NiGeometryData_IndexSort(unsigned short** pusIndex0, unsigned short** pusIndex1,
                                          unsigned int mask)
{
    unsigned short m_usPassCountLocal = m_08;
    unsigned int uiBytes = (unsigned int)m_usPassCountLocal * 2;
    *pusIndex0 = (unsigned short*)_NiMalloc_00aa1070(uiBytes);
    *pusIndex1 = (unsigned short*)_NiMalloc_00aa1070(uiBytes);

    for (unsigned short i = 0; i < m_usPassCountLocal; i++)
    {
        (*pusIndex0)[i] = i;
    }

    NiGeometryData_IndexQSort(*pusIndex0, mask, 0, (int)m_usPassCountLocal - 1);

    for (unsigned short j = 0; j < m_usPassCountLocal; j++)
    {
        (*pusIndex1)[(*pusIndex0)[j]] = j;
    }
}

namespace fnv_00a66a60 {
extern MemoryManager g_memoryManager;



class GeometryDataA66A
{
  public:
    int unk00, unk04;
    unsigned short m_usVertices;
    unsigned short m_usGeometryFlags;
    unsigned short m_usTrianglePoints;
    unsigned short m_usDirtyFlags;
    int unk10, unk14, unk18, unk1C;
    NiPoint3* m_pkVertex;
    NiPoint3* m_pkNormal;

    unsigned int GetNormalBinormalTangentMethod() const
    {
        return m_usTrianglePoints & 0xf000;
    }
    void SetNormalBinormalTangentMethod(unsigned int eMethod)
    {
        m_usTrianglePoints = (unsigned short)((m_usTrianglePoints & 0xfff) | eMethod);
    }

    void NiGeometryData_StoreNormalBinormalTangent(unsigned int eNBTMethod);
};

// Sets the normal binormal tangent method, reallocating m_pkNormal to hold one or three NiPoint3 per vertex depending on eMethod.
// @fnv 0x00a66a60
// src: COMMUNITY 0x00a66a60
// pdb: NiGeometryData::StoreNormalBinormalTangent | NiGeometryData.obj | retail, upstream name already matches, high
// pdb params: eNBTMethod
// pdb locals: pkNormal, uiFactor, uiIndex
void GeometryDataA66A::NiGeometryData_StoreNormalBinormalTangent(unsigned int eNBTMethod)
{
    if (GetNormalBinormalTangentMethod() == eNBTMethod)
        return;
    SetNormalBinormalTangentMethod(eNBTMethod);
    if (!m_pkNormal)
        return;

    unsigned int uiMultiplier = 1;
    if (eNBTMethod)
        uiMultiplier = 3;
    NiPoint3* pkNewNormals = new (g_memoryManager) NiPoint3[m_usVertices * uiMultiplier];
    for (unsigned int i = 0; i < m_usVertices; i++)
        pkNewNormals[i] = m_pkNormal[i];
    if (eNBTMethod)
    {
        memset(&pkNewNormals[m_usVertices], 0, sizeof(NiPoint3));
    }
    g_memoryManager.DeallocateAlias(m_pkNormal);
    m_pkNormal = pkNewNormals;
}
}  // namespace fnv_00a66a60

class FUN_00a67dd0_cls
{
  public:
    unsigned int NiGeometryData_ChoosePivot(unsigned short* pusIndex, unsigned int mask, int l, int r);
    int NiGeometryData_VertexCompare(unsigned int v0, unsigned int v1, unsigned int mask);
    void NiGeometryData_IndexQSort(unsigned short* pusIndex, unsigned int mask, int l, int r);
};

// Reorders the unsigned-short entries in pArr between iLo and iHi using pivot selection and CompareVertices.
// @fnv 0x00a67dd0
// src: XBOX_PDB 0x00a67dd0
// pdb: NiGeometryData::IndexQSort | NiGeometryData.obj | retail, upstream name already matches, high
// pdb params: pusIndex, mask, l, r
// pdb locals: j, iPivot, i, usTmp
void FUN_00a67dd0_cls::NiGeometryData_IndexQSort(unsigned short* pusIndex, unsigned int mask, int l, int r)
{
    if (r <= l)
        return;

    unsigned short* pBase = pusIndex;
    for (;;)
    {
        int j = r + 1;
        int i = l - 1;
        unsigned int pivot = NiGeometryData_ChoosePivot(pBase, mask, l, r);
        for (;;)
        {
            do
            {
                --j;
            } while (NiGeometryData_VertexCompare(pivot, pBase[j], mask) < 0);
            do
            {
                ++i;
            } while (NiGeometryData_VertexCompare(pBase[i], pivot, mask) < 0);
            if (i >= j)
                break;
            unsigned short t = pBase[i];
            pBase[i] = pBase[j];
            pBase[j] = t;
        }
        if (j == r)
        {
            r = j - 1;
        }
        else
        {
            NiGeometryData_IndexQSort(pBase, mask, l, j);
            l = j + 1;
        }
        if (r <= l)
            return;
    }
}
