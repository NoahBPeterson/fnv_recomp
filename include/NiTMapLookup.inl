#pragma once

#include "NiTMapBase.h"

// Lookup borrows the node and does not depend on its allocation policy.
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
