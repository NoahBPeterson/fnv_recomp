#pragma once
#include "NiSequenceMap.h"
#include "NiD3DShaderMapStorage.inl"

// The PC instantiates the same bucket storage and pool policy as the
// shader maps. Values are sequence references, never raw shader pointers.
template<> SequenceMapBase::NiTMapBase(unsigned size) { AllocateShaderBuckets(*this, size); }
template<> SequenceMapBase::~NiTMapBase()
{
    RemoveAll();
    _NiFree_00aa10f0(m_ppkHashTable);
}

template<> unsigned SequenceMapBase::KeyToHashIndex(const char* key) const
{
    return static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(key) % m_uiHashSize);
}

template<> bool SequenceMapBase::IsKeysEqual(const char* left, const char* right) const
{
    return left == right;
}

// @fnv 0x00a4d5f0
template<> void SequenceMapBase::SetValue(EntryType* item, const char* key, SequenceRef value)
{
    item->m_key = key;
    item->m_val = value;
}

// 00a89af0: the base policy does not own keys. DeleteItem releases the value.
template<> void SequenceMapBase::ClearValue(EntryType*) {}

template<> void SequenceMapBase::RemoveAll() { DrainShaderBuckets(*this); }

template<> SequencePointerMap::NiTPointerMap(unsigned size) : SequenceMapBase(size) {}
template<> SequencePointerMap::~NiTPointerMap() { RemoveAll(); }

template<> SequenceMapBase::EntryType* SequencePointerMap::NewItem()
{
    return ::new (m_kItemCount.Allocate()) EntryType{};
}

template<> void SequencePointerMap::DeleteItem(EntryType* item)
{
    item->m_val = nullptr;
    item->~EntryType();
    m_kItemCount.Deallocate(item);
}

template<> SequenceStringMap::NiTStringTemplateMap(unsigned size, bool copy)
    : SequencePointerMap(size), m_bCopy(copy) {}

// @fnv 0x00a4d660
template<> SequenceStringMap::~NiTStringTemplateMap() { FreeOwnedShaderNames(*this); }

// @fnv 0x00a4d6d0
template<> unsigned SequenceStringMap::KeyToHashIndex(const char* key) const
{
    return ShaderNameBucket(key, m_uiHashSize);
}

template<> bool SequenceStringMap::IsKeysEqual(const char* left, const char* right) const
{
    return NiStricmp(left, right) == 0;
}

template<> void SequenceStringMap::SetValue(EntryType* item, const char* key, SequenceRef value)
{
    item->m_key = SaveShaderKey(key, m_bCopy);
    item->m_val = value;
}

template<> void SequenceStringMap::ClearValue(EntryType* item)
{
    if (m_bCopy)
        _NiFree_00aa10f0(const_cast<char*>(item->m_key));
}

template<> SequenceTable::NiTStringPointerMap(unsigned size, bool copy)
    : SequenceStringMap(size, copy) {}
template<> SequenceTable::~NiTStringPointerMap() = default;

// E927F0: called only on a string map. The borrowed key can point
// inside the old value, so replace it before releasing that sequence.
template<> void SequenceMapBase::SetAt(const char* key, SequenceRef value)
{
    const unsigned bucket = KeyToHashIndex(key);
    for (auto item = m_ppkHashTable[bucket]; item; item = item->m_pkNext)
    {
        if (IsKeysEqual(key, item->m_key))
        {
            if (!static_cast<SequenceStringMap*>(this)->m_bCopy)
                item->m_key = key;
            item->m_val = value;
            return;
        }
    }
    auto item = ::new (m_kItemCount.Allocate()) EntryType{};
    SetValue(item, key, value);
    item->m_pkNext = m_ppkHashTable[bucket];
    m_ppkHashTable[bucket] = item;
    ++m_kItemCount.m_uiCount;
}
