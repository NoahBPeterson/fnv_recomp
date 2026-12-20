#pragma once

#ifndef FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NIPOINTER_INLINE_BODIES
#endif

#include "NiAVObject.h"
#include "NiProperty.h"
#include "NiTListItem.h"

// The game includes this in NiAVObject.cpp. The standalone Gamebryo check
// compiles the same lookup without needing the rest of the renderer.
typedef NiTListItem<NiPointer<NiProperty> > NiAttachedPropertyItem;
FNV_NI_LAYOUT_CHECK(NiAttachedProperty_next, offsetof(NiAttachedPropertyItem, m_pkNext), 0, 0);
FNV_NI_LAYOUT_CHECK(NiAttachedProperty_value, offsetof(NiAttachedPropertyItem, m_element), 8, 16);

// @fnv 0x00a59d30
// pdb: NiAVObject::GetProperty | NiAVObject.obj | retail, upstream name already matches, high
// PC uses a signed upper bound and searches attached properties in list order.
// The inherited geometry property-state cache is a separate lookup.
NiProperty* NiAVObject::GetProperty(unsigned int type)
{
    const int iType = static_cast<int>(type);
    if (iType >= NiProperty::COUNT)
        return 0;
    NiAttachedPropertyItem* pos = m_kPropertyList.m_pkHead;
    while (pos)
    {
        NiProperty* property = pos->m_element.m_pObject;
        pos = pos->m_pkNext;
        if (property && static_cast<int>(property->GetType()) == iType)
            return property;
    }
    return 0;
}

void _NiFree_00aa10f0(void*);

// PC 0057C5D0 looks up the held object by identity, not by type. Links here
// are allocated by AddPropertyLink, so use the same release as FreeProperties.
static void UnlinkAttachedProperty(NiAVObject& object, NiProperty* property)
{
    auto& list = object.m_kPropertyList;
    for (auto* link = list.m_pkHead; link; link = link->m_pkNext)
    {
        if (link->m_element.m_pObject != property)
            continue;
        if (link->m_pkPrev)
            link->m_pkPrev->m_pkNext = link->m_pkNext;
        else
            list.m_pkHead = link->m_pkNext;
        if (link->m_pkNext)
            link->m_pkNext->m_pkPrev = link->m_pkPrev;
        else
            list.m_pkTail = link->m_pkPrev;
        NiPointer<NiProperty> removed(link->m_element);
        link->~NiAttachedPropertyItem();
        _NiFree_00aa10f0(link);
        --list.m_kItemCount.m_uiCount;
        return;
    }
}

// @fnv 0x00a5aac0
void NiAVObject::RemoveProperty(unsigned int type, NiPointer<NiProperty>& output)
{
    const int iType = static_cast<int>(type);
    if (iType < NiProperty::COUNT)
    {
        auto* link = m_kPropertyList.m_pkHead;
        while (link)
        {
            NiPointer<NiProperty> current(link->m_element);
            link = link->m_pkNext;
            if (current.m_pObject && static_cast<int>(current->GetType()) == iType)
            {
                UnlinkAttachedProperty(*this, current.m_pObject);
                output = current;
                return;
            }
        }
    }
    output = nullptr;
}

// @fnv 0x00a5b230
void NiAVObject::RemoveProperty(unsigned int type)
{
    NiPointer<NiProperty> removed;
    RemoveProperty(type, removed);
}
