// Production owner: nigeometrydata.cpp. May be compiled in a dedicated translation
// unit to use the vertex streams independently of save/load and clone support.
#include "NiGeometryIterators.h"
#include "NiGeometryData.h"
#include "BSPackedAdditionalGeometryData.h"
#include "MemoryManagerGlobals.h"
#include "NiLayoutCheck.h"
#include <cstring>

// PC 0x011f4880 is shared by geometry data objects, not a per-mesh field.
// Assigning this pointer does not acquire a group-owned allocation.
NiObjectGroup* g_geometryObjectGroup = nullptr;

// @fnv 0x00a669c0
NiObjectGroup* NiGeometryData::GetGroup()
{
    return g_geometryObjectGroup;
}

// @fnv 0x00a669d0
void NiGeometryData::SetGroup(NiObjectGroup* group)
{
    g_geometryObjectGroup = group;
}

// @fnv 0x00a67020 - despite the inherited name, this copies the bound OUT.
void NiGeometryData::SetObjectBound(NiBound* output)
{
    if (output)
    {
        output->m_kCenter = m_kBound.m_kCenter;
        output->m_fRadius = m_kBound.m_fRadius;
    }
}

// @fnv 0x00a66f90
unsigned int NiGeometryData::GetBlockAllocationSize()
{
    unsigned int stride = m_pkVertex ? sizeof(NiPoint3) : 0;
    if (m_pkNormal)
        stride += (m_usDataFlags & NBT_METHOD_MASK ? 3u : 1u) * sizeof(NiPoint3);
    if (m_pkColor)
        stride += sizeof(NiColorA);
    if (m_pkTexture && (m_usDataFlags & TEXTURE_SET_MASK))
        stride += sizeof(NiPoint2);
    return NiObject::GetBlockAllocationSize() + m_usVertices * stride;
}

// @fnv 0x00a669f0 - allocate for the full capacity, including both tangent
// planes when present. Initializing a reused buffer clears all three planes.
void NiGeometryData::EnsureNormals(bool initialize)
{
    const unsigned int planes = (m_usDataFlags & NBT_METHOD_MASK) ? 3u : 1u;
    const unsigned int bytes = m_usVertices * planes * sizeof(NiPoint3);
    if (!m_pkNormal)
        m_pkNormal = static_cast<NiPoint3*>(g_memoryManager.Allocate(bytes));
    if (initialize && bytes)
        std::memset(m_pkNormal, 0, bytes);
}

// @fnv 0x00a67090
void NiGeometryData::SetDirtyFlags(unsigned int flags)
{
    if (!m_spAdditionalGeomData.m_pObject || !m_spAdditionalGeomData.m_pObject->IsPacked())
        m_usDirtyFlags |= flags & 0x0fff;
}

// @fnv 0x00a66c00 - the renderer may still own data discarded from the CPU arrays.
bool NiGeometryData::ContainsVertexData(int kind)
{
    if (m_pkBuffData && static_cast<RendererData*>(m_pkBuffData)->IsKindEnabled(kind))
        return true;
    switch (kind)
    {
        case 0: return m_pkVertex != nullptr;
        case 3: return m_pkNormal != nullptr;
        case 4: return m_pkColor != nullptr;
        case 13:
        case 14: return m_pkNormal && (m_usDataFlags & NBT_METHOD_MASK);
        default:
            // The PC fallback tests only the low bit, unlike the hardware stream count.
            return kind >= 5 && kind <= 12 && m_pkTexture && (m_usDataFlags & TEXTURE_SET_MASK) >= kind - 4;
    }
}

FNV_NI_LAYOUT_CHECK(NiGeometryIterator_size, sizeof(NiGeometryIterator), 0x0c, 0x10);
FNV_NI_LAYOUT_CHECK(NiGeometryIterator_compressed, offsetof(NiGeometryIterator, compressed), 0x08, 0x0c);
FNV_NI_LAYOUT_CHECK(NiGeometryData_position, offsetof(NiGeometryData, m_pkVertex), 0x20, 0x28);
FNV_NI_LAYOUT_CHECK(NiGeometryData_normal, offsetof(NiGeometryData, m_pkNormal), 0x24, 0x30);
FNV_NI_LAYOUT_CHECK(NiGeometryData_color, offsetof(NiGeometryData, m_pkColor), 0x28, 0x38);
FNV_NI_LAYOUT_CHECK(NiGeometryData_texture, offsetof(NiGeometryData, m_pkTexture), 0x2c, 0x40);
FNV_NI_LAYOUT_CHECK(NiGeometryData_agd, offsetof(NiGeometryData, m_spAdditionalGeomData), 0x30, 0x48);
FNV_NI_LAYOUT_CHECK(NiGeometryData_locked, offsetof(NiGeometryData, m_bVBLocked), 0x3a, 0x5a);
FNV_NI_LAYOUT_CHECK(NiGeometryData_write, offsetof(NiGeometryData, m_bVBLockWrite), 0x3b, 0x5b);
FNV_NI_LAYOUT_CHECK(NiGeometryData_size, sizeof(NiGeometryData), 0x40, 0x60);
FNV_NI_LAYOUT_CHECK(NiAGD_block_size, sizeof(NiAdditionalGeometryData::NiAGDDataBlock), 0x10, 0x20);
FNV_NI_LAYOUT_CHECK(NiAGD_block_data, offsetof(NiAdditionalGeometryData::NiAGDDataBlock, data), 0x08, 0x10);
FNV_NI_LAYOUT_CHECK(NiAGD_block_owner, offsetof(NiAdditionalGeometryData::NiAGDDataBlock, ownsData), 0x0c, 0x18);
FNV_NI_LAYOUT_CHECK(NiAGD_stream_size, sizeof(NiAdditionalGeometryData::NiAGDDataStream), 0x1c, 0x1c);
FNV_NI_LAYOUT_CHECK(NiAGD_stream_stride, offsetof(NiAdditionalGeometryData::NiAGDDataStream, stride), 0x10, 0x10);
FNV_NI_LAYOUT_CHECK(NiAGD_streams, offsetof(NiAdditionalGeometryData, m_pkStreams), 0x14, 0x20);
FNV_NI_LAYOUT_CHECK(NiAGD_blocks, offsetof(NiAdditionalGeometryData, m_ppkBlocks), 0x20, 0x38);
FNV_NI_LAYOUT_CHECK(NiAGD_block_count, offsetof(NiAdditionalGeometryData, m_usBlockCount), 0x26, 0x42);
FNV_NI_LAYOUT_CHECK(NiAGD_size, sizeof(NiAdditionalGeometryData), 0x2c, 0x48);
FNV_NI_LAYOUT_CHECK(NiPackedAGD_flags, offsetof(BSPackedAdditionalGeometryData, m_uiShaderDeclarationIndex), 0x2c, 0x48);
FNV_NI_LAYOUT_CHECK(NiPackedAGD_size, sizeof(BSPackedAdditionalGeometryData), 0x34, 0x50);

// PC virtual slot 35: 0x0047c850 on base, 0x008d0360 on packed data.
bool NiAdditionalGeometryData::IsPacked() const { return false; }
bool BSPackedAdditionalGeometryData::IsPacked() const { return true; }

void* NiAdditionalGeometryData::NiAGDDataBlock::operator new(size_t bytes) noexcept
{
    return g_memoryManager.Allocate(static_cast<unsigned int>(bytes));
}

void NiAdditionalGeometryData::NiAGDDataBlock::operator delete(void* block) noexcept
{
    g_memoryManager.Deallocate(block);
}

// PC scalar deleting destructor 0x00a724e0. Buffer disposal is separate.
NiAdditionalGeometryData::NiAGDDataBlock::~NiAGDDataBlock() = default;

// @fnv 0x00a72510
void* NiAdditionalGeometryData::NiAGDDataBlock::AllocateBuffer(unsigned int bytes)
{
    return bytes ? g_memoryManager.Allocate(bytes) : nullptr;
}

// PC 0x0109cf58 slots 2 and 3 both point at the ret 8 at 0x00d070a0.
// Only renderer-backed blocks need to map or unmap their storage.
void NiAdditionalGeometryData::NiAGDDataBlock::LockBuffer(void*, unsigned int) {}
void NiAdditionalGeometryData::NiAGDDataBlock::UnlockBuffer(void*, unsigned int) {}

// @fnv 0x00a72530
void NiAdditionalGeometryData::NiAGDDataBlock::FreeBuffer(void* buffer)
{
    g_memoryManager.Deallocate(!buffer && ownsData ? data : buffer);
}

// @fnv 0x00a727c0
NiAdditionalGeometryData::NiAGDDataBlock* NiAdditionalGeometryData::CreateNiAGDDataBlock()
{
    return new NiAGDDataBlock;
}

// @fnv 0x00a72590
void* NiAdditionalGeometryData::LockDataBlock(unsigned int index, unsigned int& size)
{
    size = 0;
    if (index >= m_usBlockCount || !m_ppkBlocks || !m_ppkBlocks[index])
        return nullptr;

    NiAGDDataBlock* block = m_ppkBlocks[index];
    size = block->size;
    block->LockBuffer(nullptr, 0);
    return block->data;
}

// @fnv 0x00a725d0
void NiAdditionalGeometryData::UnlockDataBlock(unsigned int index)
{
    if (index >= m_usBlockCount || !m_ppkBlocks || !m_ppkBlocks[index])
        return;

    m_ppkBlocks[index]->UnlockBuffer(nullptr, 0);
    ++m_uiRevision;
}

// @fnv 0x00a72720
bool NiAdditionalGeometryData::GetDataStream(unsigned int index, unsigned char*& data, unsigned int& type,
                                            unsigned short& count, unsigned int& totalSize,
                                            unsigned int& unitSize, unsigned int& stride)
{
    if (index >= m_uiStreamCount || !m_pkStreams)
        return false;

    const NiAGDDataStream& stream = m_pkStreams[index];
    type = stream.type;
    if (!type)
        return false;

    // These outputs are written even when the subsequent block lookup fails.
    count = m_usVertexCount;
    totalSize = stream.totalSize;
    unitSize = stream.unitSize;
    stride = stream.stride;

    // The PC comparison is strictly greater. At equality only access a
    // spare slot if one actually exists, never one past the allocation.
    if (stream.blockIndex > m_usBlockCount || !m_ppkBlocks ||
        (stream.blockIndex == m_usBlockCount && stream.blockIndex >= m_usBlockCapacity))
        return false;
    const NiAGDDataBlock* block = m_ppkBlocks[stream.blockIndex];
    if (!block || stream.blockOffset > block->size || (!block->data && stream.blockOffset))
        return false;

    data = stream.blockOffset ? block->data + stream.blockOffset : block->data;
    return true;
}

// @fnv 0x00a67360
bool NiGeometryData::LockPackedVertexData(bool writeAccess)
{
    if (m_bVBLocked)
        return false;
    NiAdditionalGeometryData* additional = m_spAdditionalGeomData.m_pObject;
    if (additional && additional->IsPacked())
    {
        // A write request releases block zero up front. A read request
        // instead locks it until UnlockPackedVertexData.
        if (writeAccess)
            additional->UnlockDataBlock(0);
        else
        {
            unsigned int size;
            additional->LockDataBlock(0, size);
        }
    }
    m_bVBLockWrite = writeAccess;
    m_bVBLocked = true;
    return true;
}

// @fnv 0x00a673d0
void NiGeometryData::UnlockPackedVertexData()
{
    if (!m_bVBLocked)
        return;
    NiAdditionalGeometryData* additional = m_spAdditionalGeomData.m_pObject;
    if (additional && additional->IsPacked() && !m_bVBLockWrite)
        additional->UnlockDataBlock(0);
    m_bVBLocked = false;
}

// Earlier face-generation and beam declarations for the same PC calls.
bool NiGeometryData::IsGeometryDataStreamable(bool writeAccess)
{
    return LockPackedVertexData(writeAccess);
}

bool NiGeometryData::HasAdditionalGeometryData(unsigned int writeAccess)
{
    return LockPackedVertexData(static_cast<unsigned char>(writeAccess) != 0);
}

void NiGeometryData::NiGeometryData_UnlockPackedVertexData()
{
    UnlockPackedVertexData();
}

namespace
{
BSPackedAdditionalGeometryData* GetPackedStreams(const NiGeometryData& geometry)
{
    NiAdditionalGeometryData* additional = geometry.m_spAdditionalGeomData.m_pObject;
    if (additional && additional->IsPacked())
        return static_cast<BSPackedAdditionalGeometryData*>(additional);
    return nullptr;
}

void SetGeometryIterator(NiGeometryIterator& out, NiAdditionalGeometryData* packed, unsigned int index,
                         const void* fallback, unsigned int elementSize, bool compressed = false)
{
    unsigned char* data = nullptr;
    unsigned int stride = 0;
    if (packed)
    {
        unsigned int type, totalSize, unitSize;
        unsigned short count;
        packed->GetDataStream(index, data, type, count, totalSize, unitSize, stride);
    }
    out.data = data ? data : static_cast<const unsigned char*>(fallback);
    out.stride = data ? stride : elementSize;
    out.compressed = compressed;
}
}

// @fnv 0x00a67410
void NiGeometryData::GetVerticesIterator(NiGeometryIterator& out)
{
    if (m_bVBLocked)
        SetGeometryIterator(out, GetPackedStreams(*this), 0, m_pkVertex, sizeof(NiPoint3));
}

// @fnv 0x00a675b0
void NiGeometryData::GetNormalsIterator(NiGeometryIterator& out)
{
    if (!m_bVBLocked)
        return;
    BSPackedAdditionalGeometryData* packed = GetPackedStreams(*this);
    const unsigned int index = packed && (packed->m_uiShaderDeclarationIndex & 1) ? 3 : 1;
    SetGeometryIterator(out, packed, index, m_pkNormal, sizeof(NiPoint3));
}

// @fnv 0x00a67660
void NiGeometryData::GetColorsIterator(NiGeometryIterator& out)
{
    if (!m_bVBLocked)
        return;
    BSPackedAdditionalGeometryData* packed = GetPackedStreams(*this);
    const unsigned int flags = packed ? packed->m_uiShaderDeclarationIndex : 0;
    if (packed && !(flags & 2))
        return;
    // The PC retains the compressed flag even on a failed stream lookup.
    SetGeometryIterator(out, packed, (flags & 1) ? 4 : 2, m_pkColor, sizeof(NiColorA), (flags & 0x20) != 0);
}

// @fnv 0x00a67720
void NiGeometryData::GetTextureSetIterator(unsigned int, NiGeometryIterator& out)
{
    if (!m_bVBLocked)
        return;
    // This PC branch always takes the first UV set, regardless of the argument.
    BSPackedAdditionalGeometryData* packed = GetPackedStreams(*this);
    const unsigned int flags = packed ? packed->m_uiShaderDeclarationIndex : 0;
    const unsigned int index = ((flags & 1) ? 4u : 2u) + ((flags >> 1) & 1u);
    SetGeometryIterator(out, packed, index, m_pkTexture, sizeof(NiPoint2));
}

void NiGeometryIterator::Get(unsigned int index, NiPoint3& value) const
{
    std::memcpy(&value, data + static_cast<size_t>(index) * stride, sizeof(value));
}

void NiGeometryIterator::Get(unsigned int index, NiPoint2& value) const
{
    std::memcpy(&value, data + static_cast<size_t>(index) * stride, sizeof(value));
}

// @fnv 0x00534780
void NiGeometryIterator::Get(unsigned int index, float (&rgba)[4]) const
{
    const unsigned char* src = data + static_cast<size_t>(index) * stride;
    if (!compressed)
    {
        std::memcpy(rgba, src, sizeof(rgba));
        return;
    }

    // Packed A8R8G8B8 is B,G,R,A in memory on the PC.
    rgba[0] = static_cast<float>(src[2] / 255.0);
    rgba[1] = static_cast<float>(src[1] / 255.0);
    rgba[2] = static_cast<float>(src[0] / 255.0);
    rgba[3] = static_cast<float>(src[3] / 255.0);
}
