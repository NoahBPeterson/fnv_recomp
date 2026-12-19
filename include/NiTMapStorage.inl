#pragma once

// Out-of-line definitions for the PC's scalar DFALL hash maps. Instantiate
// only in their owning units. Both vtables (0106cf68 and 01015fbc) use the
// same six policy slots. Pointer maps with a block pool are NOT this type.
#include "NiTMap.h"
#include "NiTMapIteration.inl"
#include "fnv_native_allocator.h"
#include <limits.h>
#include <stdint.h>
#include <new>
#include <type_traits>

// The bucket table uses Gamebryo raw storage; the nodes use ordinary
// game new and delete (006f99e0 / 006b8310).
// @fnv 0x006e20e0
template <class A, class K, class V>
NiTMapBase<A, K, V>::NiTMapBase(unsigned size) : m_uiHashSize(size)
{
    static_assert(std::is_same<A, DFALL<NiTMapItem<K, V>>>::value &&
                  (std::is_pointer<K>::value || std::is_unsigned<K>::value) && std::is_integral<V>::value,
                  "scalar DFALL map policy");
    if (!size || size > UINT_MAX / sizeof(*m_ppkHashTable))
        throw std::bad_alloc();
    m_kItemCount.m_uiCount = 0;
    m_ppkHashTable = static_cast<NiTMapItem<K, V>**>(
        _NiMalloc_00aa1070(static_cast<unsigned>(size * sizeof(*m_ppkHashTable))));
    if (!m_ppkHashTable)
        throw std::bad_alloc();
    for (unsigned i = 0; i < size; ++i)
        m_ppkHashTable[i] = nullptr;
}

inline uintptr_t NiMapKeyBits(unsigned key) { return key; }
inline uintptr_t NiMapKeyBits(const void* key) { return reinterpret_cast<uintptr_t>(key); }

// @fnv 0x006c6a60
template <class A, class K, class V>
unsigned NiTMapBase<A, K, V>::KeyToHashIndex(K key) const
{
    return static_cast<unsigned>(NiMapKeyBits(key) % m_uiHashSize);
}

// @fnv 0x006b81d0
template <class A, class K, class V>
bool NiTMapBase<A, K, V>::IsKeysEqual(K a, K b) const
{
    return a == b;
}

// @fnv 0x00863840
template <class A, class K, class V>
void NiTMapBase<A, K, V>::SetValue(NiTMapItem<K, V>* item, K key, V value)
{
    item->m_key = key;
    item->m_val = value;
}

// The PC's 004534f0 just returns: neither field owns any storage.
template <class A, class K, class V>
void NiTMapBase<A, K, V>::ClearValue(NiTMapItem<K, V>*) {}

// @fnv 0x00844a70
template <class K, class V>
NiTMapItem<K, V>* NiTMap<K, V>::NewItem()
{
    return new NiTMapItem<K, V>;
}

// @fnv 0x00853240
template <class K, class V>
void NiTMap<K, V>::DeleteItem(NiTMapItem<K, V>* item)
{
    item->m_val = 0;
    delete item;
}

// @fnv 0x00853130
template <class A, class K, class V>
bool NiTMapBase<A, K, V>::GetAt(K key, V& value) const
{
    for (auto* node = m_ppkHashTable[KeyToHashIndex(key)]; node; node = node->m_pkNext)
    {
        if (IsKeysEqual(key, node->m_key))
        {
            value = node->m_val;
            return true;
        }
    }
    return false;
}

// @fnv 0x00844700
template <class A, class K, class V>
void NiTMapBase<A, K, V>::SetAt(K key, V value)
{
    auto& head = m_ppkHashTable[KeyToHashIndex(key)];
    for (auto* node = head; node; node = node->m_pkNext)
    {
        if (IsKeysEqual(key, node->m_key))
        {
            node->m_val = value;
            return;
        }
    }
    auto* node = NewItem();
    SetValue(node, key, value);
    node->m_pkNext = head;
    head = node;
    ++m_kItemCount.m_uiCount;
}

// @fnv 0x00405430
template <class A, class K, class V>
bool NiTMapBase<A, K, V>::RemoveAt(K key)
{
    auto** slot = &m_ppkHashTable[KeyToHashIndex(key)];
    while (auto* node = *slot)
    {
        if (IsKeysEqual(key, node->m_key))
        {
            *slot = node->m_pkNext;
            ClearValue(node);
            DeleteItem(node);
            --m_kItemCount.m_uiCount;
            return true;
        }
        slot = &node->m_pkNext;
    }
    return false;
}

// @fnv 0x00438af0
template <class A, class K, class V>
void NiTMapBase<A, K, V>::RemoveAll()
{
    for (unsigned i = 0; i < m_uiHashSize; ++i)
    {
        auto& head = m_ppkHashTable[i];
        while (head)
        {
            auto* node = head;
            head = node->m_pkNext;
            ClearValue(node);
            DeleteItem(node);
        }
    }
    m_kItemCount.m_uiCount = 0;
}

// @fnv 0x006e21b0
template <class A, class K, class V>
NiTMapBase<A, K, V>::~NiTMapBase()
{
    RemoveAll();
    _NiFree_00aa10f0(m_ppkHashTable);
}

// @fnv 0x006e2080
template <class K, class V>
NiTMap<K, V>::NiTMap(unsigned size) : NiTMapBase<DFALL<NiTMapItem<K, V>>, K, V>(size) {}

// @fnv 0x006e2150
template <class K, class V>
NiTMap<K, V>::~NiTMap()
{
    // Drain while the concrete virtual item policy is still installed.
    this->RemoveAll();
}
