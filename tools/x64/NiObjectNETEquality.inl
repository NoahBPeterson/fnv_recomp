// Keep the array implementation and its allocator in the same include tree.
#pragma once

#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiStream.h"
#include "NiExtraData.h"
#include "NiProperty.h"
#include "NiTimeController.h"
#include "NiTPrimitiveArray.h"

// @fnv 0x00a6cd00
unsigned int __fastcall NiTimeController_ItemsInList(NiTimeController* current, int)
{
    unsigned int count = 0;
    for (; current; current = current->m_spNext.m_pObject)
        ++count;
    return count;
}

// @fnv 0x00a5c820
bool NiObjectNET::IsEqual(NiObject* other) const
{
    if (!NiObject::IsEqual(other))
        return false;
    auto* rhs = static_cast<NiObjectNET*>(other);
    if (m_kName.m_kHandle != rhs->m_kName.m_kHandle)
        return false;

    // PC builds both lists before comparing anything. Use the logical size,
    // not the non-zero count: index zero is a valid selected entry.
    NiTPrimitiveArray<unsigned short> leftIndices, rightIndices;
    for (unsigned short i = 0; i < m_usExtraDataSize; ++i)
        if (m_ppkExtra[i]->IsGeometryController())
            leftIndices.Add(i);
    for (unsigned short i = 0; i < rhs->m_usExtraDataSize; ++i)
        if (rhs->m_ppkExtra[i]->IsGeometryController())
            rightIndices.Add(i);
    if (leftIndices.m_usSize != rightIndices.m_usSize)
        return false;
    for (unsigned i = 0; i < leftIndices.m_usSize; ++i)
        if (!m_ppkExtra[leftIndices.m_pBase[i]]->IsEqual(rhs->m_ppkExtra[rightIndices.m_pBase[i]]))
            return false;

    auto* left = m_spControllers;
    auto* right = rhs->m_spControllers;
    if (NiTimeController_ItemsInList(left, 0) != NiTimeController_ItemsInList(right, 0))
        return false;
    while (left && right) {
        if (!left->IsEqual(right))
            return false;
        left = left->m_spNext.m_pObject;
        right = right->m_spNext.m_pObject;
    }
    return true;
}

// @fnv 0x00a62140
bool NiProperty::IsEqual(NiObject* other) const
{
    return NiObjectNET::IsEqual(other);
}
