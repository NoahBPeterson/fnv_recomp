// Shared by the collision unit and the independent Gamebryo build.
#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiBoundingVolumeStream.h"
#include "NiCapsuleBV.h"
#include "NiTransform.h"
#include "MemoryManagerGlobals.h"
#include "fnv_native_stream_bytes.h"
#include "fnv_native_viewer_strings.inl"
#include <memory>
#include <new>

NiCapsuleBV::NiCapsuleBV()
    : m_kCenter(NiPoint3::ZERO), m_kAxis(NiPoint3::ZERO), m_fExtent(1.0f), m_kCapsule{{}, 1.0f}
{
    m_kAxis.x = 1;
    UpdateSegment();
}

// @fnv 0x00ea0640
NiCapsuleBV::NiCapsuleBV(const NiCapsuleBV& source)
    : m_kCenter(source.m_kCenter), m_kAxis(source.m_kAxis),
      m_fExtent(source.m_fExtent), m_kCapsule{{}, source.m_kCapsule.m_fRadius}
{
    UpdateSegment();
}

// @fnv 0x00c1ba40
int NiCapsuleBV::F3() const
{
    return NiVolumeStream::Capsule;
}

// @fnv 0x00e9f1b0
void NiCapsuleBV::UpdateSegment()
{
    // The cached direction spans both ends, not a unit axis. The PC
    // calculation preserves a negative difference between extent and radius.
    const float distance = m_fExtent - m_kCapsule.m_fRadius;
    const float dx = m_kAxis.x * distance;
    const float dy = m_kAxis.y * distance;
    const float dz = m_kAxis.z * distance;
    m_kCapsule.m_kSegment.m_kOrigin.x = m_kCenter.x - dx;
    m_kCapsule.m_kSegment.m_kOrigin.y = m_kCenter.y - dy;
    m_kCapsule.m_kSegment.m_kOrigin.z = m_kCenter.z - dz;
    m_kCapsule.m_kSegment.m_kDirection.x = dx * 2.0f;
    m_kCapsule.m_kSegment.m_kDirection.y = dy * 2.0f;
    m_kCapsule.m_kSegment.m_kDirection.z = dz * 2.0f;
}

// @fnv 0x00ea0540
void NiCapsuleBV::LoadBinary(NiStream& stream)
{
    NiBoundingVolume::LoadBinary(stream);
    FnvStartup::ReadStreamValue(stream, m_kCenter.x);
    FnvStartup::ReadStreamValue(stream, m_kCenter.y);
    FnvStartup::ReadStreamValue(stream, m_kCenter.z);
    FnvStartup::ReadStreamValue(stream, m_kAxis.x);
    FnvStartup::ReadStreamValue(stream, m_kAxis.y);
    FnvStartup::ReadStreamValue(stream, m_kAxis.z);
    FnvStartup::ReadStreamValue(stream, m_fExtent);
    FnvStartup::ReadStreamValue(stream, m_kCapsule.m_fRadius);
    UpdateSegment();
}

// @fnv 0x00ea05c0
void NiCapsuleBV::SaveBinary(NiStream& stream)
{
    NiBoundingVolume::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_kCenter.x);
    FnvStartup::WriteStreamValue(stream, m_kCenter.y);
    FnvStartup::WriteStreamValue(stream, m_kCenter.z);
    FnvStartup::WriteStreamValue(stream, m_kAxis.x);
    FnvStartup::WriteStreamValue(stream, m_kAxis.y);
    FnvStartup::WriteStreamValue(stream, m_kAxis.z);
    FnvStartup::WriteStreamValue(stream, m_fExtent);
    FnvStartup::WriteStreamValue(stream, m_kCapsule.m_fRadius);
}

// @fnv 0x00e9f280
void NiCapsuleBV::Copy(const NiBoundingVolume& other)
{
    const auto& source = static_cast<const NiCapsuleBV&>(other);
    m_kCenter = source.m_kCenter;
    m_kAxis = source.m_kAxis;
    m_fExtent = source.m_fExtent;
    m_kCapsule.m_fRadius = source.m_kCapsule.m_fRadius;
    UpdateSegment();
}

// @fnv 0x00e9f170
bool NiCapsuleBV::IsEqual(const NiBoundingVolume& other) const
{
    if (other.F3() != NiVolumeStream::Capsule)
        return false;
    // EAE690 compares the cached segment and radius, not the input axes.
    return m_kCapsule == static_cast<const NiCapsuleBV&>(other).m_kCapsule;
}

bool NiCapsuleBV::IsDifferent(NiBoundingVolume* other)
{
    return NiBoundingVolume::IsDifferent(other);
}

// @fnv 0x00e9f2c0
void NiCapsuleBV::v5(NiBoundingVolume* model, void* transform)
{
    const auto& source = *static_cast<const NiCapsuleBV*>(model);
    const auto& xf = *static_cast<const NiTransform*>(transform);
    auto rotate = [&](const NiPoint3& v, unsigned i) {
        const float* row = xf.m_Rotate.m_pEntry[i];
        return static_cast<float>(double(row[1]) * v.y + double(row[0]) * v.x + double(row[2]) * v.z);
    };
    NiPoint3 center, axis;
    center.x = rotate(source.m_kCenter, 0) * xf.m_fScale;
    center.y = rotate(source.m_kCenter, 1) * xf.m_fScale;
    center.z = rotate(source.m_kCenter, 2) * xf.m_fScale;
    axis.x = rotate(source.m_kAxis, 0);
    axis.y = rotate(source.m_kAxis, 1);
    axis.z = rotate(source.m_kAxis, 2);
    m_kCenter.x = center.x + xf.m_Translate.x;
    m_kCenter.y = center.y + xf.m_Translate.y;
    m_kCenter.z = center.z + xf.m_Translate.z;
    m_kAxis = axis;
    m_fExtent = source.m_fExtent * xf.m_fScale;
    m_kCapsule.m_fRadius = source.m_kCapsule.m_fRadius * xf.m_fScale;
    UpdateSegment();
}

namespace {
NiCapsuleBV* CreateUnitCapsule()
{
    void* memory = g_memoryManager.Allocate(sizeof(NiCapsuleBV));
    return memory ? ::new (memory) NiCapsuleBV() : nullptr;
}
}

// @fnv 0x00ea0690
NiBoundingVolume* NiCapsuleBV::v6()
{
    return CreateUnitCapsule();
}

// @fnv 0x00ea0700
NiBoundingVolume* NiCapsuleBV::Clone()
{
    void* memory = g_memoryManager.Allocate(sizeof(NiCapsuleBV));
    return memory ? ::new (memory) NiCapsuleBV(*this) : nullptr;
}

// @fnv 0x00ea04b0
NiBoundingVolume* __cdecl fnv_00ea04b0::NiCapsuleBV_CreateFromStream(NiStream& stream)
{
    std::unique_ptr<NiCapsuleBV> volume(CreateUnitCapsule());
    if (volume)
        volume->LoadBinary(stream);
    return volume.release();
}

// @fnv 0x00ea0730
void NiCapsuleBV::AddViewerStrings(char* prefix, NiTPrimitiveArray<char*>* strings)
{
    strings->Add(FormatViewerText(prefix, 14, "%s = CAPSULE_BV"));
}
