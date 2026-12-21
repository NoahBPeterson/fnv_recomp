#pragma once
#include "NiTMapBase.h"

// Operate through the table's existing policy slots. A caller that only
// inserts or clears nodes need not instantiate every map's allocator.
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
