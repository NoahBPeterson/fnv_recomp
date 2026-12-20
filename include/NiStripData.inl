#pragma once

#include "NiStream.h"
#include "NiTriStripsData.h"
#include "NiObjectGroup.h"
#include "fnv_native_allocator.h"
#include "fnv_native_stream_bytes.h"
#include <new>

// @fnv 0x00a75dc0
NiTriStripsData::NiTriStripsData(unsigned short vertices, NiPoint3* positions, NiPoint3* normals,
                                NiColorA* colors, NiPoint2* textures, unsigned short textureSets,
                                NiGeometryData__DataFlags flags, unsigned short triangles,
                                unsigned short stripCount, unsigned short* lengths, unsigned short* lists)
    : NiTriBasedGeomData(vertices, positions, normals, colors, textures, textureSets, flags, triangles),
      m_usStrips(stripCount), m_pusStripLengths(lengths), m_pusStripLists(lists)
{}

// @fnv 0x00a75e20
NiTriStripsData::NiTriStripsData()
    : NiTriBasedGeomData(), m_usStrips(0), m_pusStripLengths(nullptr), m_pusStripLists(nullptr)
{}

// @fnv 0x00a75ec0
NiObject* NiTriStripsData_CreateObject()
{
    return new NiTriStripsData;
}

// @fnv 0x00a76040
NiTriStripsData::~NiTriStripsData()
{
    if (auto* group = NiGeometryData::GetGroup())
    {
        // The two allocations each hold one group reference. An omitted
        // index list or a short read can leave only the first allocation.
        if (m_pusStripLengths)
            group->DecRefCount();
        if (m_pusStripLists)
            group->DecRefCount();
    }
    else
    {
        _NiFree_00aa10f0(m_pusStripLengths);
        _NiFree_00aa10f0(m_pusStripLists);
    }
}

namespace {
unsigned short* AllocateStripBuffer(NiObjectGroup* group, unsigned count)
{
    void* buffer = group ? group->Allocate(2u * count) : _NiMalloc_00aa1070(2u * count);
    if (!buffer && count)
        throw std::bad_alloc();
    return static_cast<unsigned short*>(buffer);
}

// The wire count wraps to 16 bits on PC; it is not the sum of the lengths.
unsigned StripIndexCount(unsigned short triangles, unsigned short strips)
{
    return static_cast<unsigned short>(triangles + 2u * strips);
}
}

// @fnv 0x00a761c0
void NiTriStripsData::LoadBinary(NiStream& stream)
{
    NiTriBasedGeomData::LoadBinary(stream);
    FnvStartup::ReadStreamValue(stream, m_usStrips);
    if (!m_usStrips)
        return;
    m_pusStripLengths = AllocateStripBuffer(GetGroup(), m_usStrips);
    FnvStartup::ReadStreamBytes(stream, m_pusStripLengths, 2u * m_usStrips, 2);
    unsigned char present = 1;
    if (stream.m_uiNifFileVersion >= 0x0a000111)
        FnvStartup::ReadStreamValue(stream, present);
    if (present)
    {
        const unsigned count = StripIndexCount(m_usTriangles, m_usStrips);
        m_pusStripLists = AllocateStripBuffer(GetGroup(), count);
        FnvStartup::ReadStreamBytes(stream, m_pusStripLists, 2u * count, 2);
    }
}

// @fnv 0x00a76340
void NiTriStripsData::SaveBinary(NiStream& stream)
{
    NiTriBasedGeomData::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_usStrips);
    if (!m_usStrips)
        return;
    FnvStartup::WriteStreamBytes(stream, m_pusStripLengths, 2u * m_usStrips, 2);
    const unsigned char present = static_cast<unsigned char>(m_pusStripLists != nullptr);
    FnvStartup::WriteStreamValue(stream, present);
    if (present)
        FnvStartup::WriteStreamBytes(stream, m_pusStripLists, 2u * StripIndexCount(m_usTriangles, m_usStrips), 2);
}
