// Shared by the full collision unit and the self-contained Gamebryo link.
#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiBoundingVolumeStream.h"
#include "NiSphereBV.h"
#include "NiTransform.h"
#include "MemoryManagerGlobals.h"
#include "fnv_native_stream_bytes.h"
#include "fnv_native_viewer_strings.inl"
#include <memory>
#include <new>

NiSphereBV::NiSphereBV() : NiSphereBV(1.0f, NiPoint3::ZERO)
{}

// @fnv 0x00eab8a0
NiSphereBV::NiSphereBV(float radius, const NiPoint3& center)
    : m_kSphere{center.x, center.y, center.z, radius}
{}

int NiSphereBV::F3() const
{
    return NiVolumeStream::Sphere;
}

// @fnv 0x00eab860
void NiSphereBV::LoadBinary(NiStream& stream)
{
    NiBoundingVolume::LoadBinary(stream);
    m_kSphere.LoadBinary(stream);
}

// @fnv 0x00eab880
void NiSphereBV::SaveBinary(NiStream& stream)
{
    NiBoundingVolume::SaveBinary(stream);
    m_kSphere.SaveBinary(stream);
}

// @fnv 0x00eab8d0
void NiSphereBV::Copy(const NiBoundingVolume& other)
{
    m_kSphere = static_cast<const NiSphereBV&>(other).m_kSphere;
}

// @fnv 0x00eab820
bool NiSphereBV::IsEqual(const NiBoundingVolume& other) const
{
    return other.F3() == NiVolumeStream::Sphere &&
           static_cast<const NiSphereBV&>(other).m_kSphere == m_kSphere;
}

bool NiSphereBV::IsDifferent(NiBoundingVolume* other)
{
    return NiBoundingVolume::IsDifferent(other);
}

// @fnv 0x00eab900
void NiSphereBV::v5(NiBoundingVolume* model, void* transform)
{
    const auto& source = static_cast<const NiSphereBV*>(model)->m_kSphere;
    const auto& xf = *static_cast<const NiTransform*>(transform);
    // The PC stages rotation, signed scaling and translation separately.
    // Read all three coordinates before writing, including in-place updates.
    float center[3];
    for (unsigned i = 0; i < 3; ++i)
    {
        const float* row = xf.m_Rotate.m_pEntry[i];
        float rotated = row[1] * source.y + row[0] * source.m_kCenter + row[2] * source.z;
        center[i] = rotated * xf.m_fScale;
    }
    m_kSphere.m_kCenter = xf.m_Translate.x + center[0];
    m_kSphere.y = xf.m_Translate.y + center[1];
    m_kSphere.z = xf.m_Translate.z + center[2];
    m_kSphere.m_fRadius = source.m_fRadius * xf.m_fScale;
}

namespace {
NiSphereBV* AllocateSphereVolume()
{
    void* memory = g_memoryManager.Allocate(sizeof(NiSphereBV));
    return memory ? ::new (memory) NiSphereBV() : nullptr;
}
}

// @fnv 0x00eac170
NiBoundingVolume* __cdecl NiSphereBV_CreateFromStream(NiStream& stream)
{
    std::unique_ptr<NiSphereBV> sphere(AllocateSphereVolume());
    if (sphere)
        sphere->LoadBinary(stream);
    return sphere.release();
}

// @fnv 0x00eac200
NiBoundingVolume* NiSphereBV::v6()
{
    return AllocateSphereVolume();
}

// @fnv 0x00eacac0
NiBoundingVolume* NiSphereBV::Clone()
{
    void* memory = g_memoryManager.Allocate(sizeof(NiSphereBV));
    return memory ? ::new (memory) NiSphereBV(*this) : nullptr;
}

// @fnv 0x00eacb00
NiBoundingVolume* __cdecl ConvertLozengeToSphereBoundingVolume(NiStream& stream)
{
    // Legacy tag 3: center, two axes, two extents, radius. Each component
    // is a separate read; the converted volume is saved as a normal sphere.
    NiPoint3 center;
    FnvStartup::ReadStreamValue(stream, center.x);
    FnvStartup::ReadStreamValue(stream, center.y);
    FnvStartup::ReadStreamValue(stream, center.z);
    float ignored;
    for (unsigned i = 0; i < 8; ++i)
        FnvStartup::ReadStreamValue(stream, ignored);
    float radius;
    FnvStartup::ReadStreamValue(stream, radius);
    void* memory = g_memoryManager.Allocate(sizeof(NiSphereBV));
    return memory ? ::new (memory) NiSphereBV(radius, center) : nullptr;
}

// @fnv 0x00eacbe0
void NiSphereBV::AddViewerStrings(char* prefix, NiTPrimitiveArray<char*>* strings)
{
    strings->Add(FormatViewerText(prefix, 13, "%s = SPHERE_BV"));
    NiPoint3 center;
    center.x = m_kSphere.m_kCenter;
    center.y = m_kSphere.y;
    center.z = m_kSphere.z;
    strings->Add(center.GetViewerString_00a59af0("     center"));
    const int hundredths = static_cast<int>(m_kSphere.m_fRadius * 100.0);
    strings->Add(FormatViewerLine(prefix, 30, "     radius = %g", hundredths / 100.0));
}
