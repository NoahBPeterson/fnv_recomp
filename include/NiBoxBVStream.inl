// The full collision unit and the independent Win32 provider share these
// methods. The separate box intersection routines do not own the vtable.
#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiBoundingVolumeStream.h"
#include "NiBoxBV.h"
#include "NiTransform.h"
#include "MemoryManagerGlobals.h"
#include "fnv_native_viewer_strings.inl"
#include <memory>
#include <new>

namespace {
NiPoint3 BoxPoint(float x, float y, float z)
{
    NiPoint3 point;
    point.x = x;
    point.y = y;
    point.z = z;
    return point;
}

NiBoxBV* CreateUnitBox()
{
    void* memory = g_memoryManager.Allocate(sizeof(NiBoxBV));
    return memory ? ::new (memory) NiBoxBV() : nullptr;
}
}

// PC 011A946C..011A949B: identity axes followed by unit extents.
NiBoxBV::NiBoxBV()
    : NiBoxBV(BoxPoint(1, 1, 1), NiPoint3::ZERO, BoxPoint(1, 0, 0),
              BoxPoint(0, 1, 0), BoxPoint(0, 0, 1))
{}

// @fnv 0x00ea0820
NiBoxBV::NiBoxBV(const NiPoint3& extents, const NiPoint3& center, const NiPoint3& x,
                 const NiPoint3& y, const NiPoint3& z)
    : m_kBox{center, {x, y, z}, {extents.x, extents.y, extents.z}}
{}

int NiBoxBV::F3() const
{
    return NiVolumeStream::Box;
}

// @fnv 0x00ea07e0
void NiBoxBV::LoadBinary(NiStream& stream)
{
    NiBoundingVolume::LoadBinary(stream);
    m_kBox.LoadBinary(stream);
}

// @fnv 0x00ea0800
void NiBoxBV::SaveBinary(NiStream& stream)
{
    NiBoundingVolume::SaveBinary(stream);
    m_kBox.SaveBinary(stream);
}

// @fnv 0x00ea7490
NiBoundingVolume* __cdecl NiBoxBV_CreateFromStream(NiStream& stream)
{
    std::unique_ptr<NiBoxBV> box(CreateUnitBox());
    if (box)
        box->LoadBinary(stream);
    return box.release();
}

// @fnv 0x00ea74f0
NiBoundingVolume* NiBoxBV::v6()
{
    return CreateUnitBox();
}

// @fnv 0x00ea7d10
NiBoundingVolume* NiBoxBV::Clone()
{
    void* memory = g_memoryManager.Allocate(sizeof(NiBoxBV));
    return memory ? ::new (memory) NiBoxBV(*this) : nullptr;
}

// @fnv 0x00ea08a0
void NiBoxBV::Copy(const NiBoundingVolume& other)
{
    m_kBox = static_cast<const NiBoxBV&>(other).m_kBox;
}

// @fnv 0x00ea07a0
bool NiBoxBV::IsEqual(const NiBoundingVolume& other) const
{
    return other.F3() == NiVolumeStream::Box &&
           static_cast<const NiBoxBV&>(other).m_kBox == m_kBox;
}

bool NiBoxBV::IsDifferent(NiBoundingVolume* other)
{
    return NiBoundingVolume::IsDifferent(other);
}

// @fnv 0x00eab7b0
void NiBoxBV::AddViewerStrings(char* prefix, NiTPrimitiveArray<char*>* strings)
{
    strings->Add(FormatViewerText(prefix, 10, "%s = BOX_BV"));
}

// @fnv 0x00ea08c0
void NiBoxBV::v5(NiBoundingVolume* model, void* transform)
{
    const auto& source = static_cast<const NiBoxBV*>(model)->m_kBox;
    const auto& xf = *static_cast<const NiTransform*>(transform);
    const auto rotate = [&](const NiPoint3& p) {
        const auto component = [&](const float* row) {
            return row[0] * p.x + row[1] * p.y + row[2] * p.z;
        };
        const auto& matrix = xf.m_Rotate.m_pEntry;
        return BoxPoint(component(matrix[0]), component(matrix[1]), component(matrix[2]));
    };
    const NiPoint3 rotated = rotate(source.m_kCenter);
    m_kBox.m_kCenter = BoxPoint(rotated.x * xf.m_fScale + xf.m_Translate.x,
                                rotated.y * xf.m_fScale + xf.m_Translate.y,
                                rotated.z * xf.m_fScale + xf.m_Translate.z);
    for (unsigned i = 0; i < 3; ++i)
    {
        m_kBox.m_akAxis[i] = rotate(source.m_akAxis[i]);
        m_kBox.m_afExtent[i] = source.m_afExtent[i] * xf.m_fScale;
    }
}
