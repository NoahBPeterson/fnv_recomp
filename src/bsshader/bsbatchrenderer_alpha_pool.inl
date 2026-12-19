#include <cstddef>
#include <new>
#include "../../include/NiLayoutCheck.h"
#include "../../include/NiTPointerAllocator.h"

// Geometry groups belong to the renderer. Only their three-word list items
// come from BSCore's shared NiTPointerAllocator<unsigned> pool.
namespace BSAlphaPool
{
using Item = NiTListItem_BSBatchRenderer__GeometryGroup___;
using List = NiTPointerList_BSBatchRenderer__GeometryGroup___;
using Group = BSBatchRenderer__GeometryGroup;

FNV_NI_LAYOUT_CHECK(AlphaItemSize, sizeof(Item), 12, 24);
FNV_NI_LAYOUT_CHECK(AlphaItemPrev, offsetof(Item, m_pkPrev), 4, 8);
FNV_NI_LAYOUT_CHECK(AlphaItemValue, offsetof(Item, m_element), 8, 16);

// 0x00b9ac80: insert before the first strictly lower depth. Equal depths
// retain their submission order. The append case uses the same allocator.
inline void InsertSorted(List& list, Group* group)
{
    Item* next = list.m_pkHead;
    while (next && !(next->m_element->m_fProjectionDepth < group->m_fProjectionDepth))
        next = next->m_pkNext;

    Item* prev = next ? next->m_pkPrev : list.m_pkTail;
    NiTPointerAllocator<unsigned> allocator;
    Item* item = ::new (allocator.Allocate()) Item{next, prev, group};
    if (prev)
        prev->m_pkNext = item;
    else
        list.m_pkHead = item;
    if (next)
        next->m_pkPrev = item;
    else
        list.m_pkTail = item;
    ++list.m_kItemCount.m_uiCount;
}

inline void FreeItem(Item* item)
{
    item->m_element = nullptr;
    item->m_pkPrev = nullptr;
    item->~Item();
    NiTPointerAllocator<unsigned> allocator;
    allocator.Deallocate(item);
}

// 0x00e7db70 / 0x00e7d7f0: remove the first matching pointer only.
inline void Remove(List& list, Group* group)
{
    Item* item = list.m_pkHead;
    while (item && item->m_element != group)
        item = item->m_pkNext;
    if (!item)
        return;

    if (item->m_pkPrev)
        item->m_pkPrev->m_pkNext = item->m_pkNext;
    else
        list.m_pkHead = item->m_pkNext;
    if (item->m_pkNext)
        item->m_pkNext->m_pkPrev = item->m_pkPrev;
    else
        list.m_pkTail = item->m_pkPrev;
    FreeItem(item);
    --list.m_kItemCount.m_uiCount;
}
}

// 0x00b71300: callers such as ClearAlphaLists already released the groups.
void NiTPointerList_BSBatchRenderer__GeometryGroup___::FUN_00b71300()
{
    while (m_pkHead)
    {
        auto* item = m_pkHead;
        m_pkHead = item->m_pkNext;
        BSAlphaPool::FreeItem(item);
    }
    m_pkTail = nullptr;
    m_kItemCount.m_uiCount = 0;
}
