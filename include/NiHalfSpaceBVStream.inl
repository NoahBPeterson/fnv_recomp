// Shared by the collision unit and the independent Gamebryo build.
#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiBoundingVolumeStream.h"
#include "NiHalfSpaceBV.h"
#include "NiTransform.h"
#include "MemoryManagerGlobals.h"
#include "fnv_native_stream_bytes.h"
#include "fnv_native_viewer_strings.inl"
#include <memory>
#include <new>

// @fnv 0x00e9e680
NiHalfSpaceBV::NiHalfSpaceBV(const NiPoint3& point, const NiPoint3& normal)
    : m_kCenter(point)
{
    SetFromPlane(NiPlane(normal, point));
}

NiHalfSpaceBV::NiHalfSpaceBV(const NiHalfSpaceBV& source)
{
    SetFromPlane(source.m_kHalfSpacePlane);
    m_kCenter = source.m_kCenter;
}

// @fnv 0x00e9cbb0
void NiHalfSpaceBV::SetFromPlane(const NiPlane& plane)
{
    NiPoint3 normal;
    normal.x = plane.m_kNormal;
    normal.y = plane.y;
    normal.z = plane.z;
    const double constant = plane.m_fConstant;
    const float length = normal.UnitizeGetLength();
    m_kHalfSpacePlane.m_kNormal = normal.x;
    m_kHalfSpacePlane.y = normal.y;
    m_kHalfSpacePlane.z = normal.z;
    // The original divides even when the normal is under the cutoff.
    m_kHalfSpacePlane.m_fConstant = static_cast<float>(constant / length);
}

// @fnv 0x00e9e670
int NiHalfSpaceBV::F3() const
{
    return NiVolumeStream::HalfSpace;
}

// @fnv 0x00e9cb50
void NiHalfSpaceBV::LoadBinary(NiStream& stream)
{
    NiBoundingVolume::LoadBinary(stream);
    // Loading, unlike construction, must not normalize the plane.
    FnvStartup::ReadStreamValue(stream, m_kHalfSpacePlane.m_kNormal);
    FnvStartup::ReadStreamValue(stream, m_kHalfSpacePlane.y);
    FnvStartup::ReadStreamValue(stream, m_kHalfSpacePlane.z);
    FnvStartup::ReadStreamValue(stream, m_kHalfSpacePlane.m_fConstant);
    FnvStartup::ReadStreamValue(stream, m_kCenter.x);
    FnvStartup::ReadStreamValue(stream, m_kCenter.y);
    FnvStartup::ReadStreamValue(stream, m_kCenter.z);
}

// @fnv 0x00e9cb80
void NiHalfSpaceBV::SaveBinary(NiStream& stream)
{
    NiBoundingVolume::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_kHalfSpacePlane.m_kNormal);
    FnvStartup::WriteStreamValue(stream, m_kHalfSpacePlane.y);
    FnvStartup::WriteStreamValue(stream, m_kHalfSpacePlane.z);
    FnvStartup::WriteStreamValue(stream, m_kHalfSpacePlane.m_fConstant);
    FnvStartup::WriteStreamValue(stream, m_kCenter.x);
    FnvStartup::WriteStreamValue(stream, m_kCenter.y);
    FnvStartup::WriteStreamValue(stream, m_kCenter.z);
}

// @fnv 0x00e9cc10
void NiHalfSpaceBV::Copy(const NiBoundingVolume& other)
{
    // Unlike Clone, Copy leaves the receiving center alone.
    SetFromPlane(static_cast<const NiHalfSpaceBV&>(other).m_kHalfSpacePlane);
}

// @fnv 0x00e9cc20
bool NiHalfSpaceBV::IsEqual(const NiBoundingVolume& other) const
{
    if (other.F3() != NiVolumeStream::HalfSpace)
        return false;
    const auto& rhs = static_cast<const NiHalfSpaceBV&>(other).m_kHalfSpacePlane;
    return m_kHalfSpacePlane.m_kNormal == rhs.m_kNormal && m_kHalfSpacePlane.y == rhs.y &&
           m_kHalfSpacePlane.z == rhs.z && m_kHalfSpacePlane.m_fConstant == rhs.m_fConstant;
}

bool NiHalfSpaceBV::IsDifferent(NiBoundingVolume* other)
{
    return NiBoundingVolume::IsDifferent(other);
}

// @fnv 0x00e9cc60
void NiHalfSpaceBV::v5(NiBoundingVolume* model, void* transform)
{
    const auto& source = static_cast<const NiHalfSpaceBV*>(model)->m_kHalfSpacePlane;
    const auto& xf = *static_cast<const NiTransform*>(transform);
    float normal[3];
    for (unsigned i = 0; i < 3; ++i)
    {
        const float* row = xf.m_Rotate.m_pEntry[i];
        normal[i] = static_cast<float>(double(row[1]) * source.y + double(row[0]) * source.m_kNormal +
                                      double(row[2]) * source.z);
    }
    const auto& offset = xf.m_Translate;
    const float translated = static_cast<float>(double(offset.y) * normal[1] + double(offset.x) * normal[0] +
                                                double(offset.z) * normal[2]);
    m_kHalfSpacePlane.m_kNormal = normal[0];
    m_kHalfSpacePlane.y = normal[1];
    m_kHalfSpacePlane.z = normal[2];
    m_kHalfSpacePlane.m_fConstant = static_cast<float>(translated + double(xf.m_fScale) * source.m_fConstant);
}

namespace {
NiHalfSpaceBV* CreateUnitHalfSpace()
{
    NiPoint3 up = NiPoint3::ZERO;
    up.y = 1;
    void* memory = g_memoryManager.Allocate(sizeof(NiHalfSpaceBV));
    return memory ? ::new (memory) NiHalfSpaceBV(NiPoint3::ZERO, up) : nullptr;
}
}

// @fnv 0x00e9e700
NiBoundingVolume* NiHalfSpaceBV::v6()
{
    return CreateUnitHalfSpace();
}

// @fnv 0x00e9e730
NiBoundingVolume* NiHalfSpaceBV::Clone()
{
    void* memory = g_memoryManager.Allocate(sizeof(NiHalfSpaceBV));
    return memory ? ::new (memory) NiHalfSpaceBV(*this) : nullptr;
}

// @fnv 0x00e9e780
NiBoundingVolume* __cdecl NiHalfSpaceBV_CreateFromStream(NiStream& stream)
{
    std::unique_ptr<NiHalfSpaceBV> volume(CreateUnitHalfSpace());
    if (volume)
        volume->LoadBinary(stream);
    return volume.release();
}

// @fnv 0x00e9e7d0
void NiHalfSpaceBV::AddViewerStrings(char* prefix, NiTPrimitiveArray<char*>* strings)
{
    strings->Add(FormatViewerText(prefix, 16, "%s = HALFSPACE_BV"));
}
