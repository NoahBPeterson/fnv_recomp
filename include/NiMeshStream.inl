// Mesh attribute streams. Owned by nigeometrydata.cpp and also built by the
// isolated scene archive. All array components on the wire are 32-bit floats.
#include "NiStream.h"
#include "NiGeometryData.h"
#include "NiAdditionalGeometryData.h"
#include "NiObjectGroup.h"
#include "NiSphere.h"
#include "MemoryManagerGlobals.h"
#include "fnv_native_nistream.h"
#include "fnv_native_stream_bytes.h"
#include <cstring>
#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <type_traits>

namespace {
template<class T>
unsigned MeshArrayBytes(unsigned count)
{
    if (count > (std::numeric_limits<unsigned>::max)() / sizeof(T))
        throw std::length_error("NIF mesh array size overflow");
    return count * static_cast<unsigned>(sizeof(T));
}

// Advance the group's allocation cursor once for each present array. Until
// the record is complete, unwinding must return those slices in reverse order.
struct ReleaseMeshArray
{
    NiObjectGroup* group;

    void operator()(void* data) const noexcept
    {
        if (group)
        {
            group->m_pvFree = data;
            group->DecRefCount();
        }
        else
            g_memoryManager.Deallocate(data);
    }
};

template<class T>
using MeshArray = std::unique_ptr<T[], ReleaseMeshArray>;

template<class T>
MeshArray<T> AllocateMeshArray(NiStream& stream, NiObjectGroup* group, unsigned count, bool hasPayload)
{
    static_assert(std::is_trivially_destructible<T>::value, "Mesh arrays release raw storage");
    const unsigned bytes = MeshArrayBytes<T>(count);
    if (hasPayload && bytes > FnvNif::RemainingBlockBytes(stream))
        throw std::runtime_error("Mesh attribute exceeds its NIF block");

    auto* data = static_cast<T*>(group ? group->Allocate(bytes) : g_memoryManager.Allocate(bytes));
    if (!data)
    {
        if (group)
            throw std::runtime_error("Mesh attribute exceeds its NIF object group");
        throw std::bad_alloc();
    }
    MeshArray<T> result(data, ReleaseMeshArray{group});
    // PC 0x00a68274: only independent arrays run the color constructors.
    // Group slices already point into the stream's block of raw attributes.
    if (!group)
        for (unsigned i = 0; i < count; ++i)
            ::new (static_cast<void*>(data + i)) T;
    return result;
}

bool ReadMeshPresence(NiStream& stream)
{
    if (stream.m_uiNifFileVersion < 0x04010000)
    {
        unsigned marker;
        FnvStartup::ReadStreamValue(stream, marker);
        return marker != 0;
    }
    unsigned char marker;
    FnvStartup::ReadStreamValue(stream, marker);
    return marker != 0;
}
}

// @fnv 0x00a634f0
unsigned int NiStream::GetIDFromGroup(NiObjectGroup* group)
{
    for (unsigned i = 0; i < m_kGroups.m_usSize; ++i)
        if (m_kGroups.m_pBase[i] == group)
            return i;
    return 0;
}

// @fnv 0x00a67aa0
void NiPoint2::LoadBinary(NiStream* stream, NiPoint2* points, unsigned count)
{
    FnvStartup::ReadStreamBytes(*stream, points, MeshArrayBytes<NiPoint2>(count), sizeof(float));
}

// @fnv 0x00a67ae0
void NiPoint2::SaveBinary(NiStream* stream, NiPoint2* points, unsigned count)
{
    FnvStartup::WriteStreamBytes(*stream, points, MeshArrayBytes<NiPoint2>(count), sizeof(float));
}

// @fnv 0x00a67ea0
void NiGeometryData::LoadBinary(NiStream& stream)
{
    using FnvStartup::ReadStreamBytes;
    using FnvStartup::ReadStreamValue;
    const unsigned version = stream.m_uiNifFileVersion;
    const unsigned bsVersion = stream.m_BSStreamHeader.uiVersion;
    const bool hasPayload = bsVersion < 0x13 || m_bSaveVertexData;

    // The group pointer is shared, not stored inside this object. Restore it
    // on a malformed record after releasing any in-progress allocations.
    auto* previousGroup = NiGeometryData::GetGroup();
    try
    {
        NiObject::LoadBinary(stream);
        if (version >= 0x0a010072)
        {
            unsigned groupID;
            ReadStreamValue(stream, groupID);
            NiGeometryData::SetGroup(stream.GetObjectGroup(groupID));
        }

        unsigned short vertices;
        ReadStreamValue(stream, vertices);
        if (version >= 0x0a000110)
        {
            ReadStreamValue(stream, m_ucKeepFlags);
            ReadStreamValue(stream, m_ucCompressFlags);
        }

        MeshArray<NiPoint3> positions;
        if (ReadMeshPresence(stream))
        {
            positions = AllocateMeshArray<NiPoint3>(stream, GetGroup(), vertices, hasPayload);
            const unsigned bytes = MeshArrayBytes<NiPoint3>(vertices);
            if (hasPayload)
                ReadStreamBytes(stream, positions.get(), bytes, sizeof(float));
            else
                std::memset(positions.get(), 0, bytes);
        }

        unsigned short flags = m_usDataFlags;
        unsigned normalCount = vertices;
        if (version >= 0x0a000002)
        {
            ReadStreamValue(stream, flags);
            if (flags & NBT_METHOD_MASK)
                normalCount *= 3;
        }
        MeshArray<NiPoint3> normals;
        if (ReadMeshPresence(stream))
        {
            normals = AllocateMeshArray<NiPoint3>(stream, GetGroup(), normalCount, hasPayload);
            if (hasPayload)
                ReadStreamBytes(stream, normals.get(), MeshArrayBytes<NiPoint3>(normalCount), sizeof(float));
        }

        NiSphere bound;
        bound.LoadBinary(stream);
        MeshArray<NiColorA> colors;
        if (ReadMeshPresence(stream))
        {
            colors = AllocateMeshArray<NiColorA>(stream, GetGroup(), vertices, hasPayload);
            if (hasPayload)
                ReadStreamBytes(stream, colors.get(), MeshArrayBytes<NiColorA>(vertices), sizeof(float));
        }

        if (version < 0x0500000a)
        {
            unsigned short oldFlags;
            ReadStreamValue(stream, oldFlags);
            flags = static_cast<unsigned short>((flags & ~TEXTURE_SET_MASK) | (oldFlags & TEXTURE_SET_MASK));
        }
        else if (version < 0x0a000002)
            ReadStreamValue(stream, flags);
        if (version < 0x04010000)
        {
            unsigned obsoleteTexturePointer;
            ReadStreamValue(stream, obsoleteTexturePointer);
        }

        // Older Bethesda blocks can contain several UV sets. Retain the
        // first, consume the others without charging them to the object group.
        const unsigned sets = bsVersion < 0x1b ? flags & 0x1fu : 0u;
        if (sets > 1)
            flags |= TEXTURE_SET_MASK;
        MeshArray<NiPoint2> texture;
        if (flags & TEXTURE_SET_MASK)
        {
            texture = AllocateMeshArray<NiPoint2>(stream, GetGroup(), vertices, hasPayload);
            if (hasPayload)
            {
                NiPoint2::LoadBinary(&stream, texture.get(), vertices);
                if (sets > 1)
                {
                    const unsigned extra = (sets - 1) * vertices;
                    auto ignored = AllocateMeshArray<NiPoint2>(stream, nullptr, extra, true);
                    NiPoint2::LoadBinary(&stream, ignored.get(), extra);
                }
            }
        }
        if (version >= 0x0500000a)
            ReadStreamValue(stream, m_usDirtyFlags);
        if (version >= 0x0a030007)
            stream.ReadLinkID();

        m_usVertices = vertices;
        m_usDataFlags = flags;
        m_kBound.m_kCenter.x = bound.m_kCenter;
        m_kBound.m_kCenter.y = bound.y;
        m_kBound.m_kCenter.z = bound.z;
        m_kBound.m_fRadius = bound.m_fRadius;
        m_pkVertex = positions.release();
        m_pkNormal = normals.release();
        m_pkColor = colors.release();
        m_pkTexture = texture.release();
    }
    catch (...)
    {
        NiGeometryData::SetGroup(previousGroup);
        throw;
    }
}

// @fnv 0x00a68520
void NiGeometryData::SaveBinary(NiStream& stream)
{
    using FnvStartup::WriteStreamBytes;
    using FnvStartup::WriteStreamValue;
    NiObject::SaveBinary(stream);
    WriteStreamValue(stream, stream.GetIDFromGroup(NiGeometryData::GetGroup()));
    WriteStreamValue(stream, m_usVertices);
    WriteStreamValue(stream, m_ucKeepFlags);
    WriteStreamValue(stream, m_ucCompressFlags);
    WriteStreamValue(stream, m_pkVertex != nullptr);
    if (m_pkVertex && m_bSaveVertexData)
        WriteStreamBytes(stream, m_pkVertex, MeshArrayBytes<NiPoint3>(m_usVertices), sizeof(float));

    if (!m_pkTexture)
        m_usDataFlags = static_cast<unsigned short>(m_usDataFlags & ~TEXTURE_SET_MASK);
    WriteStreamValue(stream, m_usDataFlags);
    WriteStreamValue(stream, m_pkNormal != nullptr);
    if (m_pkNormal && m_bSaveVertexData)
    {
        const unsigned count = m_usVertices * (m_usDataFlags & NBT_METHOD_MASK ? 3u : 1u);
        WriteStreamBytes(stream, m_pkNormal, MeshArrayBytes<NiPoint3>(count), sizeof(float));
    }

    NiSphere bound{m_kBound.m_kCenter.x, m_kBound.m_kCenter.y, m_kBound.m_kCenter.z, m_kBound.m_fRadius};
    bound.SaveBinary(stream);
    WriteStreamValue(stream, m_pkColor != nullptr);
    if (m_pkColor && m_bSaveVertexData)
        WriteStreamBytes(stream, m_pkColor, MeshArrayBytes<NiColorA>(m_usVertices), sizeof(float));
    if (m_usVertices && m_pkTexture && (m_usDataFlags & TEXTURE_SET_MASK) && m_bSaveVertexData)
        NiPoint2::SaveBinary(&stream, m_pkTexture, m_usVertices);

    WriteStreamValue(stream, static_cast<unsigned short>(m_usDirtyFlags & CONSISTENCY_MASK));
    stream.SaveLinkID(m_spAdditionalGeomData.m_pObject);
}
