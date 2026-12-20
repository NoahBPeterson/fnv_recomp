#pragma once

#include "NiStream.h"
#include "NiTriStripsDynamicData.h"
#include "NiRTTI.h"
#include "NiViewerStrings.h"
#include "fnv_native_stream_bytes.h"

// PC 0x00fb6230 initializes 0x011f5e8c with parent 0x011f4a70.
const NiRTTI NiTriStripsDynamicData::ms_kRTTI("NiTriStripsDynamicData", &NiTriStripsData::ms_kRTTI);

// @fnv 0x00a92340
NiTriStripsDynamicData::NiTriStripsDynamicData(
    unsigned short vertices, NiPoint3* positions, NiPoint3* normals, NiColorA* colors, NiPoint2* textures,
    unsigned short textureSets, NiGeometryData__DataFlags flags, unsigned short triangles,
    unsigned short strips, unsigned short* lengths, unsigned short* indices,
    unsigned short activeVertices, unsigned short activeTriangles)
    : NiTriStripsData(vertices, positions, normals, colors, textures, textureSets, flags, triangles,
                      strips, lengths, indices),
      m_usActiveVertices(activeVertices), m_usActiveTriangles(activeTriangles)
{
    // The constructor keeps the total strip length. Only an explicit call
    // to SetActiveTriangleCount changes lengths[0].
}

NiTriStripsDynamicData::NiTriStripsDynamicData()
    : NiTriStripsData(), m_usActiveVertices(0), m_usActiveTriangles(0)
{}

// @fnv 0x00a923f0
NiObject* NiTriStripsDynamicData_CreateObject()
{
    return new NiTriStripsDynamicData;
}

// @fnv 0x00a92470
const NiRTTI* NiTriStripsDynamicData::GetRTTI() const
{
    return &ms_kRTTI;
}

// @fnv 0x00a924d0
void NiTriStripsDynamicData::LoadBinary(NiStream& stream)
{
    NiTriStripsData::LoadBinary(stream);
    FnvStartup::ReadStreamValue(stream, m_usActiveVertices);
    FnvStartup::ReadStreamValue(stream, m_usActiveTriangles);
}

// @fnv 0x00a92530
void NiTriStripsDynamicData::SaveBinary(NiStream& stream)
{
    NiTriStripsData::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_usActiveVertices);
    FnvStartup::WriteStreamValue(stream, m_usActiveTriangles);
}

// @fnv 0x00a92590
void NiTriStripsDynamicData::GetViewerStrings(NiViewerStringsArray* lines)
{
    NiTriStripsData::GetViewerStrings(lines);
    AppendViewerString(*lines, NiViewerStrings_NiGetViewerString_Title(ms_kRTTI.m_pcName));
    AppendViewerString(*lines, NiGetViewerString_00a7d490("m_usActiveVertices", m_usActiveVertices));
    AppendViewerString(*lines, NiGetViewerString_00a7d490("m_usActiveTriangles", m_usActiveTriangles));
}
