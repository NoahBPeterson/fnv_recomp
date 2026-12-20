#pragma once

#include "NiStream.h"
#include "NiTriShapeData.h"
#include "NiSharedNormalBlock.h"
#include "MemoryManagerGlobals.h"
#include "fnv_native_allocator.h"
#include "fnv_native_nistream.h"
#include "fnv_native_stream_bytes.h"
#include <memory>
#include <new>
#include <stdexcept>

// @fnv 0x00a7b630
NiTriShapeData::NiTriShapeData(unsigned short vertices, NiPoint3* positions, NiPoint3* normals,
                               NiColorA* colors, NiPoint2* textures, unsigned short textureSets,
                               NiGeometryData__DataFlags flags, unsigned short triangles, unsigned short* indices) throw()
    : NiTriBasedGeomData(vertices, positions, normals, colors, textures, textureSets, flags, triangles),
      m_uiTriListLength(3u * m_usTriangles), m_pusTriList(indices),
      m_pkSharedNormals(nullptr), m_usSharedNormalsArraySize(0), m_pkSNAMemoryBlocks(nullptr)
{}

// @fnv 0x00a7b690
NiTriShapeData::NiTriShapeData()
    : NiTriBasedGeomData(), m_uiTriListLength(0), m_pusTriList(nullptr),
      m_pkSharedNormals(nullptr), m_usSharedNormalsArraySize(0), m_pkSNAMemoryBlocks(nullptr)
{}

// @fnv 0x00a7b790
NiObject* NiTriShapeData_CreateObject()
{
    return new NiTriShapeData;
}

// @fnv 0x00a7b870
NiTriShapeData__SharedNormalArray::NiTriShapeData__SharedNormalArray() noexcept
    : m_usNormalCount(0), m_pusNormalIndices(nullptr)
{}

void* NiTriShapeData__SNAMemBlock::operator new(std::size_t bytes)
{
    if (void* memory = g_memoryManager.Allocate(static_cast<unsigned>(bytes)))
        return memory;
    throw std::bad_alloc();
}

void NiTriShapeData__SNAMemBlock::operator delete(void* memory) noexcept
{
    g_memoryManager.Deallocate(memory);
}

NiTriShapeData__SNAMemBlock::NiTriShapeData__SNAMemBlock(unsigned capacity, NiTriShapeData__SNAMemBlock* next)
    : m_pIndices(static_cast<unsigned short*>(_NiMalloc_00aa1070(2u * capacity))),
      m_pCurrentIndex(m_pIndices), m_uiIndexCapacity(capacity), m_uiRemaining(capacity), m_pkNext(next)
{
    if (!m_pIndices)
        throw std::bad_alloc();
}

// @fnv 0x00a7b880
NiTriShapeData__SNAMemBlock::~NiTriShapeData__SNAMemBlock()
{
    _NiFree_00aa10f0(m_pIndices);
    delete m_pkNext;
}

// @fnv 0x00a7b8c0
NiTriShapeData::~NiTriShapeData()
{
    if (m_pusTriList)
        _NiFree_00aa10f0(m_pusTriList);
    delete m_pkSNAMemoryBlocks;
    g_memoryManager.Deallocate(m_pkSharedNormals);
}

// @fnv 0x00a7b940
void NiTriShapeData::LoadBinary(NiStream& stream)
{
    NiTriBasedGeomData::LoadBinary(stream);
    FnvStartup::ReadStreamValue(stream, m_uiTriListLength);
    unsigned char present = 1;
    if (stream.m_uiNifFileVersion >= 0x0a000111)
        FnvStartup::ReadStreamValue(stream, present);
    if (present && m_uiTriListLength)
    {
        // Direct streams may lack a sized block. Bound the allocation before
        // converting the 32-bit element count to a byte count.
        if (m_uiTriListLength > FnvNif::RemainingBlockBytes(stream) / 2u || m_uiTriListLength > 0x02000000u)
            throw std::length_error("Invalid NiTriShapeData triangle list size");
        m_pusTriList = static_cast<unsigned short*>(_NiMalloc_00aa1070(2u * m_uiTriListLength));
        if (!m_pusTriList)
            throw std::bad_alloc();
        FnvStartup::ReadStreamBytes(stream, m_pusTriList, 2u * m_uiTriListLength, 2);
    }

    FnvStartup::ReadStreamValue(stream, m_usSharedNormalsArraySize);
    if (!m_usSharedNormalsArraySize)
        return;
    if (m_usSharedNormalsArraySize > FnvNif::RemainingBlockBytes(stream) / 2u)
        throw std::length_error("Invalid NiTriShapeData shared normal row count");

    const unsigned bytes = static_cast<unsigned>(sizeof(*m_pkSharedNormals) * m_usSharedNormalsArraySize);
    m_pkSharedNormals = static_cast<NiTriShapeData__SharedNormalArray*>(g_memoryManager.Allocate(bytes));
    if (!m_pkSharedNormals)
        throw std::bad_alloc();
    // PC 0x00a7b870: each row begins with a zero count and a null pointer.
    for (unsigned i = 0; i < m_usSharedNormalsArraySize; ++i)
        ::new (static_cast<void*>(m_pkSharedNormals + i)) NiTriShapeData__SharedNormalArray{};
    m_pkSNAMemoryBlocks = new NiTriShapeData__SNAMemBlock(m_usSharedNormalsArraySize, nullptr);
    for (unsigned i = 0; i < m_usSharedNormalsArraySize; ++i)
    {
        unsigned short count;
        FnvStartup::ReadStreamValue(stream, count);
        if (!count)
            continue;
        if (count > FnvNif::RemainingBlockBytes(stream) / 2u)
            throw std::length_error("Invalid NiTriShapeData shared normal count");

        // First fit, newest block first. The PC doubles the head's capacity,
        // so an input that would still overrun that block cannot be loaded.
        auto* block = m_pkSNAMemoryBlocks;
        while (block && count > block->m_uiRemaining)
            block = block->m_pkNext;
        if (!block)
        {
            const unsigned capacity = m_pkSNAMemoryBlocks->m_uiIndexCapacity;
            if (capacity > 0x01000000u || count > 2u * capacity)
                throw std::length_error("Invalid NiTriShapeData shared normal block size");
            block = new NiTriShapeData__SNAMemBlock(2u * capacity, m_pkSNAMemoryBlocks);
            m_pkSNAMemoryBlocks = block;
        }
        unsigned short* indices = block->m_pCurrentIndex;
        block->m_uiRemaining -= count;
        block->m_pCurrentIndex += count;
        FnvStartup::ReadStreamBytes(stream, indices, 2u * count, 2);
        m_pkSharedNormals[i].m_usNormalCount = count;
        m_pkSharedNormals[i].m_pusNormalIndices = indices;
    }
}

// @fnv 0x00a7bbe0
void NiTriShapeData::SaveBinary(NiStream& stream)
{
    NiTriBasedGeomData::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_uiTriListLength);
    const unsigned char present = static_cast<unsigned char>(m_pusTriList != nullptr);
    FnvStartup::WriteStreamValue(stream, present);
    if (present)
        FnvStartup::WriteStreamBytes(stream, m_pusTriList, 2u * m_uiTriListLength, 2);

    FnvStartup::WriteStreamValue(stream, m_usSharedNormalsArraySize);
    for (unsigned i = 0; i < m_usSharedNormalsArraySize; ++i)
    {
        const auto& row = m_pkSharedNormals[i];
        FnvStartup::WriteStreamValue(stream, row.m_usNormalCount);
        if (row.m_usNormalCount)
            FnvStartup::WriteStreamBytes(stream, row.m_pusNormalIndices, 2u * row.m_usNormalCount, 2);
    }
}
