#pragma once

#include "../../include/NiTPointerMap.h"
#include "../../include/NiTMapStorage.inl"
#include "../../include/NiLayoutCheck.h"

using SharedRoomMap = NiTPointerMap<NiAVObject*, bool>;
using SharedRoomBase = NiTMapBase<NiTPointerAllocator<unsigned>, NiAVObject*, bool>;
using SharedRoomEntry = NiTMapItem<NiAVObject*, bool>;

FNV_NI_LAYOUT_CHECK(RoomMapSize, sizeof(SharedRoomMap), 16, 32);
FNV_NI_LAYOUT_CHECK(RoomEntrySize, sizeof(SharedRoomEntry), 12, 24);
FNV_NI_LAYOUT_CHECK(RoomEntryKey, offsetof(SharedRoomEntry, m_key), 4, 8);
FNV_NI_LAYOUT_CHECK(RoomEntryValue, offsetof(SharedRoomEntry, m_val), 8, 16);

// 0x00b661e5: the accumulator requests 37 cleared buckets from NiMalloc.
// The node policy at 0x010adfd8 is pooled, unlike the DFALL maps. The
// hashing, key equality, assignment and ClearValue slots match NiTMapBase.
template<>
SharedRoomBase::NiTMapBase(unsigned size) : m_uiHashSize(size), m_kItemCount{}
{
    if (!size || size > UINT_MAX / sizeof(*m_ppkHashTable))
        throw std::bad_alloc();
    m_ppkHashTable = static_cast<SharedRoomEntry**>(
        _NiMalloc_00aa1070(static_cast<unsigned>(size * sizeof(*m_ppkHashTable))));
    if (!m_ppkHashTable)
        throw std::bad_alloc();
    for (unsigned i = 0; i < size; ++i)
        m_ppkHashTable[i] = nullptr;
}

template<>
SharedRoomMap::NiTPointerMap(unsigned size) : SharedRoomBase(size) {}

// PC 0x00e72e50 is also the pooled NewItem thunk in niconsolerenderer.cpp.
template<>
SharedRoomEntry* SharedRoomMap::NewItem()
{
    return ::new (m_kItemCount.Allocate()) SharedRoomEntry{};
}

// @fnv 0x00b63df0
template<>
void SharedRoomMap::DeleteItem(SharedRoomEntry* node)
{
    // The object is a borrowed key. The pool resets the next and key words.
    node->m_val = false;
    node->~SharedRoomEntry();
    m_kItemCount.Deallocate(node);
}

// @fnv 0x00b63d80
template<>
SharedRoomMap::~NiTPointerMap()
{
    // Clear before the base destructor replaces the virtual item policy
    // with its pure slots and releases the empty table (0x00b63d60).
    RemoveAll();
}

namespace
{
class SharedRoomGuard
{
    CRITICAL_SECTION* lock;
public:
    explicit SharedRoomGuard(BSShaderAccumulator& owner) : lock(SharedRoomLock(owner))
    {
        EnterCriticalSection(lock);
    }
    ~SharedRoomGuard() { LeaveCriticalSection(lock); }
    SharedRoomGuard(const SharedRoomGuard&) = delete;
    SharedRoomGuard& operator=(const SharedRoomGuard&) = delete;
};
}

// @fnv 0x00b63b10
bool BSShaderAccumulator::AddShared(NiAVObject* object)
{
    SharedRoomGuard guard(*this);
    bool value;
    if (kRoomSharedMap.GetAt(object, value))
        return false;
    kRoomSharedMap.SetAt(object, true);
    return true;
}

// @fnv 0x00b63b60
void BSShaderAccumulator::ClearSharedMap()
{
    SharedRoomGuard guard(*this);
    kRoomSharedMap.RemoveAll();
}
