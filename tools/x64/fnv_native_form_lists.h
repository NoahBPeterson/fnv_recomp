#pragma once

#include "BSSimpleList.h"
#include <functional>

namespace FnvStartup {
// Original insertion loop at 0061a380 / 0061f360. The head is embedded;
// AddHead preserves the old head in the allocated successor.
template<class T, class Before>
void InsertUnique(BSSimpleList<T*>* node, T* value, Before before)
{
    if (!node || !value)
        return;
    while (node->m_item) {
        if (node->m_item == value)
            return;
        if (before(value, node->m_item))
            break;
        if (!node->m_pkNext) {
            node->AddTail(value);
            return;
        }
        node = node->m_pkNext;
    }
    node->AddHead(value);
}

template<class T>
void InsertByAddress(BSSimpleList<T*>* node, T* value)
{
    // 0061f420 compares existing < incoming as unsigned addresses.
    InsertUnique(node, value, std::greater<T*>{});
}
}
