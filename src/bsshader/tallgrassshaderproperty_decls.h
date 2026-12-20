// Private layout shared by the two cache map providers and their consumers.
#pragma once

#define FNV64_NIPOINTER_INLINE_BODIES
#include "../../include/NiPointer.h"
#include "../../include/NiRefObject.h"
#include "../../include/NiTPointerMap.h"
#include "../../include/NiTStringTemplateMap.h"
#include "../../include/NiTMapStorage.inl"
#include "../../include/NiTListItem.h"
#include "../../include/NiTPointerList.h"
#include "tallgrass_cache.h"

extern unsigned long DAT_011c9f6c;
extern unsigned int DAT_011f9ef4, DAT_011f9ef8;

#include "tallgrass_geometry.h"

using GrassCacheMap = NiTPointerMap<unsigned long, TallGrassShaderProperty::TallGrassCacheData*>;
using GrassGeometry = NiPointer<TallGrassShaderProperty::GeometryCacheEntry>;
using GrassGeometryMap = NiTStringTemplateMap<NiTPointerMap<const char*, GrassGeometry>, GrassGeometry>;
using GrassMapAllocator = NiTPointerAllocator<unsigned>;
using GrassCacheBase = NiTMapBase<GrassMapAllocator, unsigned long, TallGrassShaderProperty::TallGrassCacheData*>;
using GrassGeometryBase = NiTMapBase<GrassMapAllocator, const char*, GrassGeometry>;

template<class A, class K, class V>
inline unsigned NiTMapBase<A, K, V>::GetCount() const { return m_kItemCount.m_uiCount; }

// 0xb61170 / 0xb61890 / 0xb617f0 all allocate their buckets using NiMalloc.
// Their virtual node policies differ: pooled nodes for the first two,
// normal game allocations for the map embedded in each grass record.
template<class M>
static typename M::EntryType** GrassBuckets(unsigned size)
{
    using Item = typename M::EntryType;
    if (!size || size > UINT_MAX / sizeof(Item*))
        throw std::bad_alloc();
    const auto bytes = static_cast<unsigned>(size * sizeof(Item*));
    auto** buckets = static_cast<Item**>(_NiMalloc_00aa1070(bytes));
    if (!buckets)
        throw std::bad_alloc();
    for (unsigned i = 0; i < size; ++i)
        buckets[i] = nullptr;
    return buckets;
}

template<>
inline GrassCacheBase::NiTMapBase(unsigned count)
    : m_uiHashSize(count), m_ppkHashTable(GrassBuckets<GrassCacheBase>(count)), m_kItemCount{} {}
template<>
inline GrassGeometryBase::NiTMapBase(unsigned count)
    : m_uiHashSize(count), m_ppkHashTable(GrassBuckets<GrassGeometryBase>(count)), m_kItemCount{} {}

template<class K, class V>
inline NiTPointerMap<K, V>::NiTPointerMap(unsigned count)
    : NiTMapBase<NiTPointerAllocator<unsigned>, K, V>(count) {}

template<class K, class V>
inline NiTPointerMap<K, V>::~NiTPointerMap()
{
    this->RemoveAll();
}

// PC 0xe72e50 / 0xe6e8a0 / 0xe6e830: three-word BSCore pool slots.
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

#if !defined(_WIN64)
using GrassGeometryEntry = TallGrassShaderProperty::GeometryCacheEntry;
static_assert(offsetof(GrassGeometryEntry, geometry) == 8 && offsetof(GrassGeometryEntry, data) == 0xc);
static_assert(offsetof(GrassGeometryEntry, field14) == 0x14 && offsetof(GrassGeometryEntry, field18) == 0x18);
static_assert(offsetof(GrassGeometryEntry, field1c) == 0x1c && offsetof(GrassGeometryEntry, field20) == 0x20);
static_assert(offsetof(GrassGeometryEntry, radiusAdjustment) == 0x28);
static_assert(offsetof(GrassGeometryEntry, owned) == 0x32 && sizeof(GrassGeometryEntry) == 0x34);
static_assert(sizeof(GrassCacheMap) == 0x10 && sizeof(GrassGeometryMap) == 0x14);
static_assert(offsetof(GrassGeometryMap, m_bCopy) == 0x10);
#endif

// The 101-entry table at +0x30 stores a terrain chunk pointer as both
// key and value (0xb6301c). These nodes use ordinary game new/delete,
// unlike the pointer-pool nodes of the two static caches.
using GrassChunkBase = NiTMapBase<DFALL<NiTMapItem<void*, void*>>, void*, void*>;
template<>
inline GrassChunkBase::NiTMapBase(unsigned count)
    : m_uiHashSize(count), m_ppkHashTable(GrassBuckets<GrassChunkBase>(count)), m_kItemCount{} {}

struct FUN_00bd8f90;
using GrassListBase = NiTPointerListBase<GrassMapAllocator, FUN_00bd8f90*>;

class TallGrassShaderProperty::TallGrassCacheData
{
public:
    struct Parameters
    {
        unsigned first;
        unsigned long id;
        float x, y, z, w;
        float scale;
        unsigned last;
    } params;
    NiTPointerList<FUN_00bd8f90*> groups;
    NiPointer<GeometryCacheEntry> geometry;
    NiTMap<void*, void*> chunks;

    TallGrassCacheData();
    ~TallGrassCacheData();
    TallGrassCacheData(const TallGrassCacheData&) = delete;
    TallGrassCacheData& operator=(const TallGrassCacheData&) = delete;
    static void* operator new(size_t size)
    {
        if (size <= UINT_MAX)
            if (void* p = MemoryManager::Instance().Allocate(static_cast<unsigned>(size)))
                return p;
        throw std::bad_alloc();
    }
    static void operator delete(void* p) { MemoryManager::Instance().Deallocate(p); }
};
using GrassRecord = TallGrassShaderProperty::TallGrassCacheData;
static_assert(sizeof(GrassRecord::Parameters) == 0x20);
#if !defined(_WIN64)
static_assert(sizeof(GrassRecord) == 0x40 && offsetof(GrassRecord, groups) == 0x20);
static_assert(offsetof(GrassRecord, geometry) == 0x2c && offsetof(GrassRecord, chunks) == 0x30);
#endif
