#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiUnionBV.h"

// @fnv 0x00e9ee60
// The PC copy constructor initializes the array only. It does not read
// or set the transient intersection index, unlike the default constructor.
NiUnionBV::NiUnionBV(const NiUnionBV& other) : m_kBoundingVolume(0, 1)
{
    const auto& entries = other.m_kBoundingVolume;
    m_kBoundingVolume.SetSize(entries.m_usSize);
    for (unsigned int i = 0; i < entries.m_usSize; ++i)
        if (auto* child = entries.m_pBase[i])
            m_kBoundingVolume.SetAt(i, child->Clone());
}
