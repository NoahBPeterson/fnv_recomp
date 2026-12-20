#pragma once
// E91FD0 needs only the installed map's virtual policies. Keep it available
// to the program destructors even in a standalone device-only build.
#include "NiTStringPointerMap.h"

template<class A, class K, class V>
bool NiTMapBase<A, K, V>::RemoveAt(K key)
{
    auto link = &m_ppkHashTable[KeyToHashIndex(key)];
    while (auto item = *link)
    {
        if (IsKeysEqual(key, item->m_key))
        {
            *link = item->m_pkNext;
            ClearValue(item);
            DeleteItem(item);
            --m_kItemCount.m_uiCount;
            return true;
        }
        link = &item->m_pkNext;
    }
    return false;
}
