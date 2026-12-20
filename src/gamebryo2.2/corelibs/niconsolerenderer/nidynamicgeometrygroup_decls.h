// Constructor implementations for this unit's shared dynamic containers.
#ifndef NIDYNAMICGEOMETRYGROUP_DECLS_H
#define NIDYNAMICGEOMETRYGROUP_DECLS_H

#include "../../../../include/NiTMapStorage.inl"
#include "fnv_native_tes_array.inl"

// 0x00e957b0 initializes two pointer maps with 37 cleared buckets each.
// Only the bucket allocation and the virtual node policy differ from the
// other numeric NiTMapBase instances. Never use DFALL nodes for these maps.
template<class V>
static NiTMapItem<unsigned, V>** AllocateGeometryBuckets(unsigned size)
{
    using Entry = NiTMapItem<unsigned, V>;
    if (!size || size > UINT_MAX / sizeof(Entry*))
        throw std::bad_alloc();
    auto** table = static_cast<Entry**>(_NiMalloc_00aa1070(unsigned(size * sizeof(Entry*))));
    if (!table)
        throw std::bad_alloc();
    std::fill_n(table, size, nullptr);
    return table;
}

using GeometrySetMapBase = NiTMapBase<NiTPointerAllocator<unsigned>, unsigned, NiVBDynamicSet*>;
using GeometryChipMapBase = NiTMapBase<NiTPointerAllocator<unsigned>, unsigned, NiVBChip*>;
template<>
inline GeometrySetMapBase::NiTMapBase(unsigned count)
    : m_uiHashSize(count), m_ppkHashTable(AllocateGeometryBuckets<NiVBDynamicSet*>(count)), m_kItemCount{} {}
template<>
inline GeometryChipMapBase::NiTMapBase(unsigned count)
    : m_uiHashSize(count), m_ppkHashTable(AllocateGeometryBuckets<NiVBChip*>(count)), m_kItemCount{} {}

template<class K, class V>
inline NiTPointerMap<K, V>::NiTPointerMap(unsigned count)
    : NiTMapBase<NiTPointerAllocator<unsigned>, K, V>(count) {}

template<class K, class V>
inline NiTPointerMap<K, V>::~NiTPointerMap()
{
    // The remaining bucket heads must be empty before base destruction.
    this->RemoveAll();
}

// PC 0x00e72e50 and 0x00e6e8a0: storage belongs to the pointer pool
// at map +0xc. Values are borrowed, never deleted by the node policy.
template<class K, class V>
inline NiTMapItem<K, V>* NiTPointerMap<K, V>::NewItem()
{
    using Entry = NiTMapItem<K, V>;
    static_assert(sizeof(Entry) <= 3 * sizeof(void*), "Map entry must fit the BSCore node pool");
    return ::new (this->m_kItemCount.Allocate()) Entry{};
}

template<class K, class V>
inline void NiTPointerMap<K, V>::DeleteItem(NiTMapItem<K, V>* item)
{
    using Entry = NiTMapItem<K, V>;
    item->m_val = nullptr;
    item->~Entry();
    this->m_kItemCount.Deallocate(item);
}

#endif
