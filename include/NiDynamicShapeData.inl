#include "NiStream.h"
#include "NiTriShapeDynamicData.h"
#include "NiRTTI.h"
#include "NiViewerStrings.h"
#include "fnv_native_stream_bytes.h"

// @fnv 0x00fb5dc0
const NiRTTI NiTriShapeDynamicData::ms_kRTTI("NiTriShapeDynamicData", &NiTriShapeData::ms_kRTTI);

// @fnv 0x00a816a0 - initialize bounds from the active range before setting capacity.
NiTriShapeDynamicData::NiTriShapeDynamicData(unsigned short vertices, NiPoint3* positions, NiPoint3* normals,
    NiColorA* colors, NiPoint2* uv, unsigned short textureSets, NiGeometryData__DataFlags flags,
    unsigned short triangles, unsigned short* indices, unsigned short activeVertices, unsigned short activeTriangles)
    : NiTriShapeData(activeVertices, positions, normals, colors, uv, textureSets, flags, activeTriangles, indices),
      m_usActiveVertices(activeVertices), m_usActiveTriangles(activeTriangles)
{
    m_usVertices = vertices;
    m_usTriangles = triangles;
    m_uiTriListLength = 3u * triangles;
}

NiTriShapeDynamicData::NiTriShapeDynamicData()
    : m_usActiveVertices(0), m_usActiveTriangles(0)
{}

// @fnv 0x00a81760
NiObject* NiTriShapeDynamicData_CreateObject()
{
    return new NiTriShapeDynamicData;
}

// @fnv 0x00a81800
const NiRTTI* NiTriShapeDynamicData::GetRTTI() const
{
    return &ms_kRTTI;
}

// @fnv 0x00a81850
void NiTriShapeDynamicData::LoadBinary(NiStream& stream)
{
    NiTriShapeData::LoadBinary(stream);
    FnvStartup::ReadStreamValue(stream, m_usActiveVertices);
    FnvStartup::ReadStreamValue(stream, m_usActiveTriangles);
}

// @fnv 0x00a818b0
void NiTriShapeDynamicData::SaveBinary(NiStream& stream)
{
    NiTriShapeData::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_usActiveVertices);
    FnvStartup::WriteStreamValue(stream, m_usActiveTriangles);
}

// @fnv 0x00a81910
void NiTriShapeDynamicData::GetViewerStrings(NiViewerStringsArray* lines)
{
    NiTriShapeData::GetViewerStrings(lines);
    AppendViewerString(*lines, NiViewerStrings_NiGetViewerString_Title(ms_kRTTI.m_pcName));
    AppendViewerString(*lines, NiGetViewerString_00a7d490("m_usActiveVertices", m_usActiveVertices));
    AppendViewerString(*lines, NiGetViewerString_00a7d490("m_usActiveTriangles", m_usActiveTriangles));
}
