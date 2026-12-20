#pragma once
#include "NiBoneLODMap.h"
#include "NiD3DShaderMapStorage.inl"
#include <cstdint>

// PC 0109a264 / 0109a284. Keys are borrowed pointers; buckets use
// Gamebryo storage, but individual nodes come from BSCore's pointer pool.
// @fnv 0x00a54060
template<> NodeMapBase::NiTMapBase(unsigned size) { AllocateShaderBuckets(*this, size); }
template<> NodeMapBase::~NiTMapBase()
{
    RemoveAll();
    _NiFree_00aa10f0(m_ppkHashTable);
}
template<> NodePointerMap::NiTPointerMap(unsigned size) : NodeMapBase(size) {}

// @fnv 0x00a540a0
// The compiler also supplies the scalar deleting entry at PC 00a54370.
template<> NodePointerMap::~NiTPointerMap() { RemoveAll(); }

template<> unsigned NodeMapBase::KeyToHashIndex(NiNode* key) const
{
    return static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(key) % m_uiHashSize);
}
template<> bool NodeMapBase::IsKeysEqual(NiNode* a, NiNode* b) const { return a == b; }
template<> void NodeMapBase::SetValue(EntryType* item, NiNode* key, unsigned value)
{
    item->m_key = key;
    item->m_val = value;
}
template<> void NodeMapBase::ClearValue(EntryType*) {}
template<> NodeMapBase::EntryType* NodePointerMap::NewItem()
{
    return ::new (m_kItemCount.Allocate()) EntryType{};
}
template<> void NodePointerMap::DeleteItem(EntryType* item)
{
    item->m_val = 0;
    item->~EntryType();
    m_kItemCount.Deallocate(item);
}
template<> void NodeMapBase::RemoveAll() { DrainShaderBuckets(*this); }

// PC 00a53c30 and 00b57ea0: a miss leaves the caller's value alone;
// replacing an existing value does not move its entry in the chain.
template<> bool NodeMapBase::GetAt(NiNode* key, unsigned& value) const
{
    for (auto* item = m_ppkHashTable[KeyToHashIndex(key)]; item; item = item->m_pkNext)
    {
        if (!IsKeysEqual(key, item->m_key))
            continue;
        value = item->m_val;
        return true;
    }
    return false;
}

// PC 01030fd4 / 01030f8c. The second map uses a four-byte key and a
// one-byte value, not the pointer-valued TESObjectREFR specialization.
template<> UsedLODMapBase::NiTMapBase(unsigned size) { AllocateShaderBuckets(*this, size); }
template<> UsedLODMapBase::~NiTMapBase()
{
    RemoveAll();
    _NiFree_00aa10f0(m_ppkHashTable);
}
template<> UsedLODMap::NiTPointerMap(unsigned size) : UsedLODMapBase(size) {}
template<> UsedLODMap::~NiTPointerMap() { RemoveAll(); }
template<> unsigned UsedLODMapBase::KeyToHashIndex(unsigned key) const { return key % m_uiHashSize; }
template<> bool UsedLODMapBase::IsKeysEqual(unsigned a, unsigned b) const { return a == b; }
template<> void UsedLODMapBase::SetValue(EntryType* item, unsigned key, bool value)
{
    item->m_key = key;
    item->m_val = value;
}
template<> void UsedLODMapBase::ClearValue(EntryType*) {}
template<> UsedLODMapBase::EntryType* UsedLODMap::NewItem()
{
    return ::new (m_kItemCount.Allocate()) EntryType{};
}
template<> void UsedLODMap::DeleteItem(EntryType* item)
{
    item->m_val = false;
    item->~EntryType();
    m_kItemCount.Deallocate(item);
}
template<> void UsedLODMapBase::RemoveAll() { DrainShaderBuckets(*this); }

// PC 00b57ea0 and 0084d310 differ in the key and payload types.
template<class Map, class Key, class Value>
static void SetBoneEntry(Map& map, Key key, Value value)
{
    const unsigned bucket = map.KeyToHashIndex(key);
    for (auto* item = map.m_ppkHashTable[bucket]; item; item = item->m_pkNext)
    {
        if (map.IsKeysEqual(key, item->m_key))
        {
            item->m_val = value;
            return;
        }
    }
    auto* item = map.NewItem();
    map.SetValue(item, key, value);
    item->m_pkNext = map.m_ppkHashTable[bucket];
    map.m_ppkHashTable[bucket] = item;
    ++map.m_kItemCount.m_uiCount;
}
template<> void NodeMapBase::SetAt(NiNode* key, unsigned value) { SetBoneEntry(*this, key, value); }
template<> void UsedLODMapBase::SetAt(unsigned key, bool value) { SetBoneEntry(*this, key, value); }
