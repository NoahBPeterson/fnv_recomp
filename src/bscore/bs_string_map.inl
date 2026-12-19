#include "bs_string_map.h"
#include <cstring>
#include <new>

template<class V> BSStringMap<V>::BSStringMap(unsigned n)
    : bucketCount(n), buckets(new Entry*[n]{}), count{}, copyKeys(true)
{
}

template<class V> BSStringMap<V>::~BSStringMap()
{
    RemoveAll();
    delete[] buckets;
}

// PC 00a0d440: XML hashes the original signed bytes. The trait map
// overrides only the hash (00a0d1b0). Both compare via 00ec68e4.
template<class V> unsigned BSStringMap<V>::KeyToHashIndex(const char* key) const
{
    unsigned hash = 0;
    while (*key)
        hash = 33 * hash + static_cast<signed char>(*key++);
    return hash % bucketCount;
}

template<class V> bool BSStringMap<V>::IsKeysEqual(const char* a, const char* b) const
{
    return _stricmp(a, b) == 0;
}

template<class V> void BSStringMap<V>::SetValue(Entry* item, const char* key, V value)
{
    if (copyKeys) {
        const size_t bytes = std::strlen(key) + 1;
        char* owned = new char[bytes];
        std::memcpy(owned, key, bytes);
        key = owned;
    }
    item->m_key = key;
    item->m_val = value;
}

template<class V> void BSStringMap<V>::ClearValue(Entry* item)
{
    if (copyKeys)
        delete[] item->m_key;
}

template<class V> auto BSStringMap<V>::NewItem() -> Entry*
{
    static_assert(sizeof(Entry) <= 3 * sizeof(void*), "map node fits Gamebryo pool");
    return ::new (count.Allocate()) Entry{};
}

template<class V> void BSStringMap<V>::DeleteItem(Entry* entry)
{
    entry->~Entry();
    count.Deallocate(entry);
}

template<class V> bool BSStringMap<V>::GetAt(const char* key, V& value) const
{
    for (Entry* p = buckets[KeyToHashIndex(key)]; p; p = p->m_pkNext) {
        if (IsKeysEqual(key, p->m_key)) {
            value = p->m_val;
            return true;
        }
    }
    return false;
}

// 00a0c900: an update retains the original copy of the key.
template<class V> void BSStringMap<V>::SetAt(const char* key, V value)
{
    Entry*& head = buckets[KeyToHashIndex(key)];
    for (Entry* p = head; p; p = p->m_pkNext) {
        if (IsKeysEqual(key, p->m_key)) {
            if (!copyKeys)
                p->m_key = key;
            p->m_val = value;
            return;
        }
    }
    Entry* p = NewItem();
    try {
        SetValue(p, key, value);
    } catch (...) {
        DeleteItem(p);
        throw;
    }
    p->m_pkNext = head;
    head = p;
    ++count.size;
}

template<class V> bool BSStringMap<V>::RemoveAt(const char* key)
{
    Entry** link = &buckets[KeyToHashIndex(key)];
    while (*link) {
        Entry* p = *link;
        if (IsKeysEqual(key, p->m_key)) {
            *link = p->m_pkNext;
            ClearValue(p);
            DeleteItem(p);
            --count.size;
            return true;
        }
        link = &p->m_pkNext;
    }
    return false;
}

template<class V> void BSStringMap<V>::RemoveAll()
{
    for (unsigned i = 0; i < bucketCount; ++i) {
        while (Entry* p = buckets[i]) {
            buckets[i] = p->m_pkNext;
            ClearValue(p);
            DeleteItem(p);
        }
    }
    count.size = 0;
}

template<class V> auto BSStringMap<V>::GetFirstPos() const -> Entry*
{
    for (unsigned i = 0; i < bucketCount; ++i)
        if (buckets[i])
            return buckets[i];
    return nullptr;
}

// PC 00a0c850, matching the traversal order of Core's unsigned map.
template<class V> void BSStringMap<V>::GetNext(Entry*& pos, const char*& key, V& value) const
{
    key = pos->m_key;
    value = pos->m_val;
    pos = pos->m_pkNext;
    if (!pos)
        for (unsigned i = KeyToHashIndex(key) + 1; i < bucketCount && !pos; ++i)
            pos = buckets[i];
}
