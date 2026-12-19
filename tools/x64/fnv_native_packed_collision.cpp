// PC factory 0x00CA34C0, load 0x00CA3F10, save 0x00CA3DC0. Geometry is
// owned in the engine heap, independent of the original x86 Havok pointers.
#include "NiStream.h"
#include "NiRTTI.h"
#include "hkPackedNiTriStripsData.h"
#include "fnv_native_allocator.h"
#include "fnv_native_nistream.h"
#include "fnv_native_stream_bytes.h"

#include <cmath>
#include <memory>
#include <new>
#include <type_traits>

namespace {
using Packed = hkPackedNiTriStripsData;
static_assert(sizeof(Packed::Triangle) == 8);
static_assert(sizeof(Packed::Point) == 12);
static_assert(sizeof(Packed::Subpart) == 12);

constexpr unsigned kMaximumArrayBytes = 0x04000000;
template<class T> using GeometryArray = std::unique_ptr<T[], decltype(&FnvMemory::Free)>;

template<class T> GeometryArray<T> ReadArray(NiStream& stream, unsigned count, unsigned component, unsigned trailer)
{
    static_assert(std::is_trivial_v<T>);
    const auto remaining = FnvNif::RemainingBlockBytes(stream);
    if (remaining < trailer || count > (remaining - trailer) / sizeof(T))
        throw std::runtime_error("Packed collision array exceeds its NIF block");
    if (count > kMaximumArrayBytes / sizeof(T))
        throw std::length_error("Packed collision array exceeds the allocation limit");
    const auto bytes = count * static_cast<unsigned>(sizeof(T));
    GeometryArray<T> data(nullptr, &FnvMemory::Free);
    if (count) {
        data.reset(static_cast<T*>(FnvMemory::Allocate(bytes, alignof(T))));
        if (!data)
            throw std::bad_alloc();
        std::uninitialized_default_construct_n(data.get(), count);
        FnvStartup::ReadStreamBytes(stream, data.get(), bytes, component);
    }
    return data;
}

void RequireFalloutLayout(const NiStream& stream)
{
    // The PC loader also has older layouts and a compression marker. Start
    // with the uncompressed 20.2.0.7/Bethesda 34 payloads used by New Vegas.
    if (stream.m_uiNifFileVersion != 0x14020007 || stream.m_BSStreamHeader.uiVersion != 34)
        throw std::runtime_error("Unsupported version of packed NIF collision data");
}
}

const NiRTTI hkPackedNiTriStripsData::ms_RTTI("hkPackedNiTriStripsData", &NiObject::ms_RTTI);
NiObject* hkPackedNiTriStripsData::CreateObject() { return new hkPackedNiTriStripsData; }
const NiRTTI* hkPackedNiTriStripsData::GetRTTI() const { return &ms_RTTI; }

hkPackedNiTriStripsData::~hkPackedNiTriStripsData()
{
    FnvMemory::Free(m_triangles);
    FnvMemory::Free(m_vertices);
    FnvMemory::Free(m_subparts);
}

bool hkPackedNiTriStripsData::IsEqual(NiObject* other) const { return this == other; }

void hkPackedNiTriStripsData::LoadBinary(NiStream& stream)
{
    RequireFalloutLayout(stream);
    unsigned triangleCount = 0, vertexCount = 0;
    unsigned char compressed = 0;
    unsigned short subpartCount = 0;
    FnvStartup::ReadStreamValue(stream, triangleCount);
    auto triangles = ReadArray<Triangle>(stream, triangleCount, 2, 7);
    FnvStartup::ReadStreamValue(stream, vertexCount);
    FnvStartup::ReadStreamValue(stream, compressed);
    if (compressed)
        throw std::runtime_error("Compressed packed NIF collision vertices are not ported");
    for (unsigned i = 0; i < triangleCount; ++i)
        for (const auto vertex : triangles[i].vertices)
            if (vertex >= vertexCount)
                throw std::runtime_error("Packed collision triangle has an invalid vertex index");
    auto vertices = ReadArray<Point>(stream, vertexCount, 4, 2);
    for (unsigned i = 0; i < vertexCount; ++i)
        if (!std::isfinite(vertices[i].x) || !std::isfinite(vertices[i].y) || !std::isfinite(vertices[i].z))
            throw std::runtime_error("Packed collision vertex is not finite");
    FnvStartup::ReadStreamValue(stream, subpartCount);
    auto subparts = ReadArray<Subpart>(stream, subpartCount, 4, 0);
    auto unassigned = vertexCount;
    for (unsigned i = 0; i < subpartCount; ++i) {
        if (subparts[i].vertexCount > unassigned)
            throw std::runtime_error("Packed collision subparts exceed the vertex count");
        unassigned -= subparts[i].vertexCount;
    }

    FnvMemory::Free(m_triangles);
    FnvMemory::Free(m_vertices);
    FnvMemory::Free(m_subparts);
    m_triangleCount = triangleCount;
    m_vertexCount = vertexCount;
    m_subpartCount = subpartCount;
    m_triangles = triangles.release();
    m_vertices = vertices.release();
    m_subparts = subparts.release();
}

void hkPackedNiTriStripsData::SaveBinary(NiStream& stream)
{
    RequireFalloutLayout(stream);
    FnvStartup::WriteStreamValue(stream, m_triangleCount);
    FnvStartup::WriteStreamBytes(stream, m_triangles, m_triangleCount * sizeof(Triangle), 2);
    FnvStartup::WriteStreamValue(stream, m_vertexCount);
    FnvStartup::WriteStreamValue(stream, static_cast<unsigned char>(0));
    FnvStartup::WriteStreamBytes(stream, m_vertices, m_vertexCount * sizeof(Point), 4);
    FnvStartup::WriteStreamValue(stream, m_subpartCount);
    FnvStartup::WriteStreamBytes(stream, m_subparts, m_subpartCount * sizeof(Subpart), 4);
}
