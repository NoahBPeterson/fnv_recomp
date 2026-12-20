// PC mesh creation and teardown. Shared by the game and the scene tests.
#ifndef FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NIPOINTER_INLINE_BODIES
#endif
#include "NiStream.h"
#include "NiGeometryData.h"
#include "NiAdditionalGeometryData.h"
#include "NiObjectGroup.h"
#include "NiRenderer.h"
#include "MemoryManagerGlobals.h"

// 0x011a9b14: only the vertex-taking constructor consumes an ID.
unsigned short NiGeometryData_ms_usNextID = 1;

// @fnv 0x00a67c00
NiGeometryData::NiGeometryData()
    : m_usVertices(0), m_usDataFlags(0), m_usDirtyFlags(0),
      m_pkVertex(nullptr), m_pkNormal(nullptr), m_pkColor(nullptr), m_pkTexture(nullptr),
      m_pkBuffData(nullptr), m_ucKeepFlags(0), m_ucCompressFlags(0),
      m_bVBLocked(false), m_bVBLockWrite(false), m_bSaveVertexData(true)
{}

// @fnv 0x00a67b20
NiGeometryData::NiGeometryData(unsigned short count, NiPoint3* vertices, NiPoint3* normals,
                               NiColorA* colors, NiPoint2* texture, unsigned short sets,
                               NiGeometryData__DataFlags method)
    : NiGeometryData()
{
    m_usVertices = count;
    m_pkVertex = vertices;
    m_pkNormal = normals;
    m_pkColor = colors;
    m_pkTexture = texture;
    m_usDataFlags = static_cast<unsigned short>((sets & 1u) | method);
    if (count && vertices)
        m_kBound.ComputeFromPoints(count, static_cast<const NiPoint3*>(vertices));
    m_usID = NiGeometryData_ms_usNextID++;
}

// @fnv 0x00a67c70
NiGeometryData::~NiGeometryData()
{
    if (NiRenderer::ms_pRenderer)
        NiRenderer::ms_pRenderer->PurgeGeometryData(this);
    m_spAdditionalGeomData = nullptr;
    if (GetGroup())
    {
        if (m_pkVertex)
            GetGroup()->DecRefCount();
        if (m_pkNormal)
            GetGroup()->DecRefCount();
        if (m_pkColor)
            GetGroup()->DecRefCount();
        if (m_pkTexture)
            GetGroup()->DecRefCount();
    }
    else
    {
        g_memoryManager.Deallocate(m_pkVertex);
        g_memoryManager.Deallocate(m_pkNormal);
        g_memoryManager.Deallocate(m_pkColor);
        g_memoryManager.Deallocate(m_pkTexture);
    }
}

// If additional geometry data is absent or not packed, updates the consistency bits of m_usDirtyFlags to eConsistency.
// @fnv 0x00a67050
// pdb: NiGeometryData::SetConsistency | NiGeometryData.obj | retail, call graph, high
// pdb params: eConsistency
void NiGeometryData::SetDataConsistency(Consistency eConsistency)
{
    if (m_spAdditionalGeomData.m_pObject != NULL && m_spAdditionalGeomData.m_pObject->IsPacked())
    {
        return;
    }
    m_usDirtyFlags = static_cast<unsigned short>((m_usDirtyFlags & ~CONSISTENCY_MASK) | eConsistency);
}

// Registers the object and its additional geometry data with the stream, returning false if either registration fails.
// @fnv 0x00a66f50
// pdb: NiGeometryData::RegisterStreamables | NiGeometryData.obj | retail, upstream name already matches, high
// pdb params: kStream
bool NiGeometryData::RegisterStreamables(NiStream& kStream)
{
    if (!NiObject::RegisterStreamables(kStream))
        return false;
    NiAdditionalGeometryData* pkAdditional = m_spAdditionalGeomData.m_pObject;
    if (pkAdditional)
    {
        if (!pkAdditional->RegisterStreamables(kStream))
            return false;
    }
    return true;
}

// @fnv 0x00a677e0
void NiGeometryData::LinkObject(NiStream& stream)
{
    NiObject::LinkObject(stream);
    if (stream.m_uiNifFileVersion >= 0x0A030007)
        m_spAdditionalGeomData = static_cast<NiAdditionalGeometryData*>(stream.GetLoadedObject());
}
