#pragma once

#include "NiAVObject.h"
#include "NiProperty.h"
#include "NiTListItem.h"
#include <new>

void* _NiMalloc_00aa1070(unsigned);

// Live attachments and NIF input use the same nodes and smart pointers.
// FreeProperties destroys each link and returns it to the Ni allocator.
inline void AddPropertyLink(NiAVObject& object, NiProperty& property)
{
    using PropertyLink = NiTListItem<NiPointer<NiProperty>>;
    auto& list = object.m_kPropertyList;
    auto* memory = _NiMalloc_00aa1070(sizeof(PropertyLink));
    if (!memory)
        throw std::bad_alloc();
    auto* link = ::new (memory) PropertyLink{};
    link->m_element = &property;
    link->m_pkPrev = nullptr;
    link->m_pkNext = list.m_pkHead;
    if (list.m_pkHead)
        list.m_pkHead->m_pkPrev = link;
    else
        list.m_pkTail = link;
    list.m_pkHead = link;
    ++list.m_kItemCount.m_uiCount;
}
