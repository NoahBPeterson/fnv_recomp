// Shared production triangle accessors, compiled in NiTriBasedGeomData.
#include "NiTriShapeDynamicData.h"
#include "NiTriStripsDynamicData.h"
#include "NiLayoutCheck.h"
#include <stddef.h>

FNV_NI_LAYOUT_CHECK(NiTriBasedGeomData_triangle_count, offsetof(NiTriBasedGeomData, m_usTriangles), 0x40, 0x60);
FNV_NI_LAYOUT_CHECK(NiTriShapeData_tri_list, offsetof(NiTriShapeData, m_pusTriList), 0x48, 0x70);
FNV_NI_LAYOUT_CHECK(NiTriStripsData_strip_lengths, offsetof(NiTriStripsData, m_pusStripLengths), 0x48, 0x70);
FNV_NI_LAYOUT_CHECK(NiTriStripsData_strip_lists, offsetof(NiTriStripsData, m_pusStripLists), 0x4c, 0x78);
FNV_NI_LAYOUT_CHECK(NiTriShapeDynamicData_active_count, offsetof(NiTriShapeDynamicData, m_usActiveTriangles), 0x5a, 0x92);
FNV_NI_LAYOUT_CHECK(NiTriStripsDynamicData_active_count, offsetof(NiTriStripsDynamicData, m_usActiveTriangles), 0x52, 0x82);

FNV_NI_LAYOUT_CHECK(NiGeometryData_vertex_count, offsetof(NiGeometryData, m_usVertices), 0x08, 0x10);
FNV_NI_LAYOUT_CHECK(NiTriShapeDynamicData_active_vertices, offsetof(NiTriShapeDynamicData, m_usActiveVertices), 0x58, 0x90);
FNV_NI_LAYOUT_CHECK(NiTriStripsDynamicData_active_vertices, offsetof(NiTriStripsDynamicData, m_usActiveVertices), 0x50, 0x80);

// @fnv 0x00a76020 - only the index count is narrowed, not the byte size.
unsigned int NiTriStripsData::GetBlockAllocationSize()
{
    const auto indices = static_cast<unsigned short>(m_usTriangles + 2u * m_usStrips);
    return NiGeometryData::GetBlockAllocationSize() + (indices + m_usStrips) * sizeof(unsigned short);
}

// @fnv 0x00a75f10
unsigned short* NiTriStripsData::GetTriangleStripData()
{
    return m_pusStripLists;
}

// PC slots 35 and 41 share 0x00a89af0 (ret 4). Static data has
// no separate active counts; only the dynamic classes change them.
void NiGeometryData::SetActiveVertexCount(unsigned short)
{}

void NiTriBasedGeomData::SetActiveTriangleCount(unsigned short)
{}

// @fnv 0x00a669e0
unsigned short NiGeometryData::GetActiveVertexCount() const
{
    return m_usVertices;
}

// The default downcasts at 0x00e7cd40 return null, and only the
// matching concrete slot returns this (0x00e68810).
NiTriStripsData* NiGeometryData::IsTriStripsData()
{
    return nullptr;
}

NiTriShapeData* NiGeometryData::IsTriShapeData()
{
    return nullptr;
}

NiTriShapeData* NiTriShapeData::IsTriShapeData()
{
    return this;
}

NiTriStripsData* NiTriStripsData::IsTriStripsData()
{
    return this;
}

// @fnv 0x00a81810
void NiTriShapeDynamicData::SetActiveVertexCount(unsigned short count)
{
    m_usActiveVertices = count;
}

// @fnv 0x00a81710
unsigned short NiTriShapeDynamicData::GetActiveVertexCount() const
{
    return m_usActiveVertices;
}

// @fnv 0x00a92480
void NiTriStripsDynamicData::SetActiveVertexCount(unsigned short count)
{
    m_usActiveVertices = count;
}

// 0x00a923a0 also reads the particle count at +0x50 on Win32.
unsigned short NiTriStripsDynamicData::GetActiveVertexCount() const
{
    return m_usActiveVertices;
}

// @fnv 0x00a81820
void NiTriShapeDynamicData::SetActiveTriangleCount(unsigned short count)
{
    m_usActiveTriangles = count;
}

// @fnv 0x00a92490
void NiTriStripsDynamicData::SetActiveTriangleCount(unsigned short count)
{
    m_usActiveTriangles = count;
    // The PC setter stores the unadjusted count, unlike GetStripData.
    if (m_usStrips)
        m_pusStripLengths[0] = count;
}

// @fnv 0x00a75f20
unsigned short NiTriBasedGeomData::GetActiveTriangleCount()
{
    return m_usTriangles;
}

// @fnv 0x00a81720
unsigned short NiTriShapeDynamicData::GetActiveTriangleCount()
{
    return m_usActiveTriangles;
}

// @fnv 0x00a923b0
unsigned short NiTriStripsDynamicData::GetActiveTriangleCount()
{
    return m_usActiveTriangles;
}

// Both base slots 43 and 44 are 0x00d3dd00 (ret 0x10). The base
// implementations leave all output arguments untouched.
void NiTriBasedGeomData::GetTriangleIndices(unsigned short, unsigned short*, unsigned short*, unsigned short*)
{}

void NiTriBasedGeomData::GetStripData(unsigned short*, const unsigned short**, const unsigned short**, unsigned int*)
{}

// @fnv 0x00a7b720
void NiTriShapeData::GetTriangleIndices(unsigned short i, unsigned short* i0,
                                        unsigned short* i1, unsigned short* i2)
{
    const unsigned int j = 3u * i;
    *i0 = m_pusTriList[j];
    *i1 = m_pusTriList[j + 1];
    *i2 = m_pusTriList[j + 2];
}

// @fnv 0x00a75e40
void NiTriStripsData::GetTriangleIndices(unsigned short i, unsigned short* i0,
                                         unsigned short* i1, unsigned short* i2)
{
    const unsigned short* indices = m_pusStripLists;
    unsigned short strip = 0;
    unsigned short count = static_cast<unsigned short>(m_pusStripLengths[strip] - 2);
    while (i >= count)
    {
        i -= count;
        indices += m_pusStripLengths[strip++];
        count = static_cast<unsigned short>(m_pusStripLengths[strip] - 2);
    }

    // Winding restarts at the first triangle of each strip.
    if (i & 1)
    {
        *i0 = indices[i + 1];
        *i1 = indices[i];
    }
    else
    {
        *i0 = indices[i];
        *i1 = indices[i + 1];
    }
    *i2 = indices[i + 2];
}

// @fnv 0x00a7b760
void NiTriShapeData::GetStripData(unsigned short* count, const unsigned short** lengths,
                                 const unsigned short** indices, unsigned int* indexCount)
{
    *count = m_usTriangles;
    *lengths = nullptr;
    *indices = m_pusTriList;
    *indexCount = 3u * m_usTriangles;
}

// @fnv 0x00a81730
void NiTriShapeDynamicData::GetStripData(unsigned short* count, const unsigned short** lengths,
                                        const unsigned short** indices, unsigned int* indexCount)
{
    *count = m_usActiveTriangles;
    *lengths = nullptr;
    *indices = m_pusTriList;
    *indexCount = 3u * m_usActiveTriangles;
}

// @fnv 0x00a75f40
void NiTriStripsData::GetStripData(unsigned short* count, const unsigned short** lengths,
                                  const unsigned short** indices, unsigned int* indexCount)
{
    *count = m_usStrips;
    *lengths = m_pusStripLengths;
    *indices = m_pusStripLists;
    // The PC performs both additions in AX before widening the result.
    *indexCount = static_cast<unsigned short>(2u * m_usStrips + m_usTriangles);
}

// @fnv 0x00a923c0
void NiTriStripsDynamicData::GetStripData(unsigned short* count, const unsigned short** lengths,
                                         const unsigned short** indices, unsigned int* indexCount)
{
    *count = 1;
    *lengths = m_pusStripLengths;
    *indices = m_pusStripLists;
    *indexCount = m_usActiveTriangles + 2u;
}
