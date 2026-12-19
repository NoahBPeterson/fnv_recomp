#pragma once

// Both native maps use a 32-bit form ID as the key. Values differ: saved
// moved references store another ID, while created cells use a list pointer.
namespace FnvTES {
constexpr unsigned WithDeferredInit(unsigned flags, bool value)
{
    return value ? flags | 0x10u : flags & ~0x10u;
}

template<class Map, class Value>
bool LookupSaveID(const Map& map, unsigned id, Value& value)
{
    if (!map.m_uiHashSize || !map.m_ppkHashTable)
        return false;
    for (const auto* node = map.m_ppkHashTable[map.KeyToHashIndex(id)]; node; node = node->m_pkNext)
        if (map.IsKeysEqual(id, node->m_key))
        {
            value = node->m_val;
            return true;
        }
    return false;
}

// 00861640. Remove only the first matching saved coordinate. The current
// node may be the embedded head, which the list must preserve.
template<class List>
unsigned TakeCreatedCell(List* list, int x, int y)
{
    for (auto* node = list; node; node = node->m_pkNext)
    {
        auto* data = node->m_item;
        if (data && data->x == x && data->y == y)
        {
            const unsigned id = data->id;
            list->Remove(data);
            delete data;
            return id;
        }
    }
    return 0;
}
} // namespace FnvTES
