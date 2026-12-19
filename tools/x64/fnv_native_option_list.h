#pragma once

// Native equivalents of the option list's folded pointer-list operations.
// The head is embedded in the list box. Nodes own links, not the menu options.
namespace FnvOptions {
template<class Node, class Item, class Compare>
void Insert(Node& head, Item* item, Compare compare)
{
    if (!item)
        return;
    Node* node = &head;
    while (node->m_item) {
        if (compare && compare(item, node->m_item) <= 0) {
            auto* next = new Node;
            next->m_item = node->m_item;
            next->m_pkNext = node->m_pkNext;
            node->m_pkNext = next;
            break;
        }
        if (!node->m_pkNext)
            node->m_pkNext = new Node;
        node = node->m_pkNext;
    }
    node->m_item = item;
}

template<class Node, class Action>
void ForEach(Node& head, Action action)
{
    for (auto* node = static_cast<decltype(head.m_pkNext)>(&head); node && node->m_item; node = node->m_pkNext)
        action(node->m_item->pTile, node->m_item->data);
}

template<class Node, class Option>
auto FindTile(Node& head, const Option* option) -> decltype(head.m_item->pTile)
{
    for (auto* node = static_cast<decltype(head.m_pkNext)>(&head); node && node->m_item; node = node->m_pkNext)
        if (node->m_item->data == option)
            return node->m_item->pTile;
    return nullptr;
}

template<class UserOption, class Option, class Display, class MarkDirty>
void RestoreDefault(Option* option, Display display, MarkDirty markDirty)
{
    auto* entry = dynamic_cast<UserOption*>(option);
    if (!entry || entry->iVal == entry->iDefaultVal)
        return;
    entry->iVal = entry->iDefaultVal;
    display(entry);
    if (entry->pfChangeFn) {
        entry->pfChangeFn(entry);
        markDirty();
    }
}
}
