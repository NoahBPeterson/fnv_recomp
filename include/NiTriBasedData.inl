#include "NiStream.h"
#include "NiBinaryStream.h"
#include "NiTriBasedGeomData.h"
#include "fnv_native_stream_bytes.h"

// Constructs a NiTriBasedGeomData by initializing the NiGeometryData base and storing the triangle count in m_usTriangles.
// @fnv 0x00a8a920
// pdb: NiTriBasedGeomData::NiTriBasedGeomData | NiTriBasedGeomData.obj | retail, call graph (shared callers), medium
// pdb note: debug build links it to NiLinesData::`scalar deleting destructor'
// pdb params: usVertices, pkVertex, pkNormal, pkColor, pkTexture, usNumTextureSets, eNBTMethod, usTriangles
NiTriBasedGeomData::NiTriBasedGeomData(unsigned short ausVertexCount, NiPoint3* apVertices, NiPoint3* apNormals,
                                       NiColorA* d, NiPoint2* apTextureCoords, unsigned short f,
                                       NiGeometryData__DataFlags aeDataFlags, unsigned short ausTriangleCount)
    : NiGeometryData(ausVertexCount, apVertices, apNormals, d, apTextureCoords, f, aeDataFlags),
      m_usTriangles(ausTriangleCount)
{}

// @fnv 0x00a8a970
NiTriBasedGeomData::NiTriBasedGeomData() : m_usTriangles(0)
{}

// @fnv 0x00a8aa30
// pdb: NiTriBasedGeomData::LoadBinary | NiTriBasedGeomData.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiTriBasedGeomData::LoadBinary(NiStream& kStream)
{
    NiGeometryData::LoadBinary(kStream);
    FnvStartup::ReadStreamValue(kStream, m_usTriangles);
}

// @fnv 0x00a8aa70
// pdb: NiTriBasedGeomData::SaveBinary | NiTriBasedGeomData.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiTriBasedGeomData::SaveBinary(NiStream& kStream)
{
    NiGeometryData::SaveBinary(kStream);
    FnvStartup::WriteStreamValue(kStream, m_usTriangles);
}

// @fnv 0x00a8a990
// pdb: NiTriBasedGeomData::~NiTriBasedGeomData | NiTriBasedGeomData.obj | debug, upstream name already matches, high
NiTriBasedGeomData::~NiTriBasedGeomData()
{}

// @fnv 0x00a8a9b0
// pdb: NiTriBasedGeomData::RegisterStreamables | NiTriBasedGeomData.obj | debug, upstream name already matches, high
// pdb params: kStream
bool NiTriBasedGeomData::RegisterStreamables(NiStream& kStream)
{
    return NiGeometryData::RegisterStreamables(kStream);
}

// @fnv 0x00a8a9a0
// pdb: NiTriBasedGeomData::LinkObject | NiTriBasedGeomData.obj | debug, upstream name already matches, high
// pdb params: kStream
void NiTriBasedGeomData::LinkObject(NiStream& kStream)
{
    NiGeometryData::LinkObject(kStream);
}
