#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiUnionBV.h"
#include "NiBoundingVolumeStream.h"
#include "MemoryManagerGlobals.h"

// @fnv 0x00e9ecd0
void NiUnionBV::Copy(const NiBoundingVolume& other)
{
    if (other.F3() != NiVolumeStream::Union)
        return;
    RemoveAllBoundingVolumes();
    const auto& entries = static_cast<const NiUnionBV&>(other).m_kBoundingVolume;
    m_kBoundingVolume.SetSize(entries.m_usSize);
    for (unsigned int i = 0; i < entries.m_usSize; ++i)
    {
        auto* child = entries.m_pBase[i];
        auto* result = child->v6();
        result->Copy(*child);
        m_kBoundingVolume.SetAt(i, result);
    }
}

// @fnv 0x00e9eef0
NiBoundingVolume* NiUnionBV::v6()
{
    void* storage = g_memoryManager.Allocate(sizeof(NiUnionBV));
    auto* result = storage ? ::new (storage) NiUnionBV : nullptr;
    result->m_kBoundingVolume.SetSize(m_kBoundingVolume.m_usSize);
    for (unsigned int i = 0; i < m_kBoundingVolume.m_usSize; ++i)
        result->m_kBoundingVolume.SetAt(i, m_kBoundingVolume.m_pBase[i]->v6());
    return result;
}
