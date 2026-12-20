// CPU mesh storage. The normal game translation units and the isolated
// scene library compile these same definitions.
#include "NiTriShapeData.h"
#include "NiTriStripsData.h"
#include "NiObjectGroup.h"
#include "MemoryManagerGlobals.h"
#include "fnv_native_allocator.h"

// @fnv 0x00a66b30
// src: COMMUNITY 0x00a66b30
// pdb: NiGeometryData::SetData | NiGeometryData.obj | retail, upstream name already matches, high
// pdb params: usVertices, pkVertex, pkNormal, pkColor, pkTexture, usNumTextureSets, eNBTMethod
// pdb locals: usActiveVertices
void NiGeometryData::SetData(unsigned short usVertices, NiPoint3* pkVertex, NiPoint3* pkNormal,
                             NiColorA* pkColor, NiPoint2* pkTexture, unsigned short usNumTextureSets,
                             unsigned short eNBTMethod)
{
    m_usVertices = usVertices;
    m_pkVertex = pkVertex;
    m_pkNormal = pkNormal;
    unsigned short actualCount = GetActiveVertexCount();  // virtual slot 36
    if (actualCount != 0 && m_pkVertex != 0)
        m_kBound.ComputeFromPoints(actualCount, m_pkVertex);
    m_pkColor = pkColor;
    m_pkTexture = pkTexture;
    m_usDataFlags = (m_usDataFlags & 0x0ffe) | (usNumTextureSets & 1) | eNBTMethod;
}

// @fnv 0x00a670c0
// src: XBOX_PDB 0x00a670c0
// pdb: NiGeometryData::Replace | NiGeometryData.obj | retail, upstream name already matches, high
// pdb params: usVertices, pkVertex, pkNormal, pkColor, pkTexture, usNumTextureSets, eNBTMethod
// pdb locals: usActiveVertices
void NiGeometryData::Replace(unsigned short usVertices, NiPoint3* pkVertex, NiPoint3* pkNormal, NiColorA* pkColor,
                              NiPoint2* pkTexture, unsigned short usNumTextureSets, unsigned short eNBTMethod)
{
    if (GetGroup())
    {
        if (pkVertex != m_pkVertex)
            GetGroup()->DecRefCount();
        if (pkNormal != m_pkNormal)
            GetGroup()->DecRefCount();
        if (pkColor != m_pkColor)
            GetGroup()->DecRefCount();
        if (pkTexture != m_pkTexture)
            GetGroup()->DecRefCount();
    }
    else
    {
        if (pkVertex != m_pkVertex)
            g_memoryManager.Deallocate(m_pkVertex);
        if (pkNormal != m_pkNormal)
            g_memoryManager.Deallocate(m_pkNormal);
        if (pkColor != m_pkColor)
            g_memoryManager.Deallocate(m_pkColor);
        if (pkTexture != m_pkTexture)
            g_memoryManager.Deallocate(m_pkTexture);
    }
    SetData(usVertices, pkVertex, pkNormal, pkColor, pkTexture, usNumTextureSets, eNBTMethod);
}

// @fnv 0x00a7b6c0 - shapes own their triangle indices independently of
// the group used for vertex attributes. Dropping the list keeps the count.
void NiTriShapeData::Replace(unsigned short triangles, unsigned short* indices)
{
    if (indices != m_pusTriList && m_pusTriList)
        _NiFree_00aa10f0(m_pusTriList);
    m_usTriangles = triangles;
    m_pusTriList = indices;
    m_uiTriListLength = triangles * 3u;
}

// @fnv 0x00a760c0
// src: XBOX_RETAIL_PDB 0x00a760c0
// pdb: NiTriStripsData::Replace | NiTriStripsData.obj | retail, object-file gap fill, high
// pdb params: usStrips, pusStripLengths, pusStripLists
// pdb locals: i
void NiTriStripsData::Replace(unsigned short count, unsigned short* lengths, unsigned short* indices)
{
    if (GetGroup())
    {
        if (lengths != m_pusStripLengths)
            GetGroup()->DecRefCount();
        if (indices != m_pusStripLists)
            GetGroup()->DecRefCount();
    }
    else
    {
        if (lengths != m_pusStripLengths)
            _NiFree_00aa10f0(m_pusStripLengths);
        if (indices != m_pusStripLists)
            _NiFree_00aa10f0(m_pusStripLists);
    }
    m_usStrips = count;
    m_pusStripLengths = lengths;
    m_pusStripLists = indices;
    m_usTriangles = 0;
    for (unsigned short i = 0; i < count; ++i)
        m_usTriangles += lengths[i] - 2;
}
