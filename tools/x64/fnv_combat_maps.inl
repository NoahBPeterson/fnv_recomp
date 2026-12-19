// NiTMap semantics for the four manager-owned maps. Only include in the
// native manager unit. The generated x86 helper allocates buckets * 4;
// entries containing pointers must instead use their actual element types.
#include "NiTMap.h"
#include "fnv_native_allocator.h"
#include <cstdint>
#include <limits>
#include <new>

#include "fnv_combat_array.inl"

namespace FnvCombat {
template<class T> uintptr_t Hash(T* key) { return reinterpret_cast<uintptr_t>(key); }
inline unsigned Hash(unsigned key) { return key; }
}

template<class A, class K, class V>
NiTMapBase<A,K,V>::NiTMapBase(unsigned buckets)
    : m_uiHashSize(buckets), m_ppkHashTable(FnvCombat::Storage<EntryType*>(buckets)), m_kItemCount{}
{
    for (unsigned i = 0; i != buckets; ++i)
        m_ppkHashTable[i] = nullptr;
}

template<class A, class K, class V>
NiTMapBase<A,K,V>::~NiTMapBase()
{
    FnvMemory::Free(m_ppkHashTable);
}

template<class A, class K, class V>
unsigned NiTMapBase<A,K,V>::KeyToHashIndex(K key) const
{
    return static_cast<unsigned>(FnvCombat::Hash(key) % m_uiHashSize);
}

template<class A, class K, class V>
bool NiTMapBase<A,K,V>::IsKeysEqual(K a, K b) const { return a == b; }

template<class A, class K, class V>
void NiTMapBase<A,K,V>::SetValue(EntryType* item, K key, V value)
{
    item->m_key = key;
    item->m_val = value;
}

template<class A, class K, class V>
void NiTMapBase<A,K,V>::ClearValue(EntryType* item)
{
    item->m_val = V{};
}

template<class A, class K, class V>
unsigned NiTMapBase<A,K,V>::GetCount() const { return m_kItemCount.m_uiCount; }

template<class A, class K, class V>
bool NiTMapBase<A,K,V>::IsEmpty() const { return !m_kItemCount.m_uiCount; }

template<class A, class K, class V>
bool NiTMapBase<A,K,V>::GetAt(K key, V& result) const
{
    for (auto* p = m_ppkHashTable[KeyToHashIndex(key)]; p; p = p->m_pkNext) {
        if (IsKeysEqual(p->m_key, key)) {
            result = p->m_val;
            return true;
        }
    }
    return false;
}

template<class A, class K, class V>
void NiTMapBase<A,K,V>::SetAt(K key, V value)
{
    auto& head = m_ppkHashTable[KeyToHashIndex(key)];
    for (auto* p = head; p; p = p->m_pkNext) {
        if (IsKeysEqual(p->m_key, key)) {
            p->m_val = value;
            return;
        }
    }
    auto* item = NewItem();
    SetValue(item, key, value);
    item->m_pkNext = head;
    head = item;
    ++m_kItemCount.m_uiCount;
}

template<class A, class K, class V>
bool NiTMapBase<A,K,V>::RemoveAt(K key)
{
    auto** link = &m_ppkHashTable[KeyToHashIndex(key)];
    while (*link) {
        auto* p = *link;
        if (IsKeysEqual(p->m_key, key)) {
            *link = p->m_pkNext;
            ClearValue(p);
            DeleteItem(p);
            --m_kItemCount.m_uiCount;
            return true;
        }
        link = &p->m_pkNext;
    }
    return false;
}

template<class A, class K, class V>
void NiTMapBase<A,K,V>::RemoveAll()
{
    for (unsigned i = 0; i < m_uiHashSize; ++i) {
        auto& head = m_ppkHashTable[i];
        while (head) {
            auto* p = head;
            head = p->m_pkNext;
            ClearValue(p);
            DeleteItem(p);
        }
    }
    m_kItemCount.m_uiCount = 0;
}

template<class A, class K, class V>
void* NiTMapBase<A,K,V>::GetFirstPos() const
{
    for (unsigned i = 0; i < m_uiHashSize; ++i)
        if (m_ppkHashTable[i])
            return m_ppkHashTable[i];
    return nullptr;
}

template<class A, class K, class V>
void NiTMapBase<A,K,V>::GetNext(void*& pos, K& key, V& value) const
{
    auto* p = static_cast<EntryType*>(pos);
    key = p->m_key;
    value = p->m_val;
    pos = p->m_pkNext;
    if (!pos) {
        for (unsigned i = KeyToHashIndex(key) + 1; i < m_uiHashSize; ++i) {
            if (m_ppkHashTable[i]) {
                pos = m_ppkHashTable[i];
                break;
            }
        }
    }
}

template<class K, class V>
NiTMap<K,V>::NiTMap(unsigned size)
    : NiTMapBase<DFALL<NiTMapItem<K,V>>, K, V>(size) {}

template<class K, class V>
NiTMap<K,V>::~NiTMap() { this->RemoveAll(); }

template<class K, class V>
NiTMapItem<K,V>* NiTMap<K,V>::NewItem()
{
    using Entry = NiTMapItem<K,V>;
    return ::new (FnvCombat::Storage<Entry>(1)) Entry{};
}

template<class K, class V>
void NiTMap<K,V>::DeleteItem(NiTMapItem<K,V>* p)
{
    using Entry = NiTMapItem<K,V>;
    p->~Entry();
    FnvMemory::Free(p);
}
