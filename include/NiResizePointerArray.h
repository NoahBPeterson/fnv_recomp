#pragma once

#include "NiTArray.h"
#include "fnv_native_allocator.h"

// PC A90180: only the slot buffer is owned here. Discarding a slot
// adjusts the occupied count; it does not delete the pointed-to item.
template <class T>
inline void NiResizePointerArray(NiTArray<T*, NiTMallocInterface<T*>>& array, unsigned capacity)
{
    if (capacity == array.m_usMaxSize)
        return;

    if (capacity < array.m_usSize)
    {
        for (unsigned i = capacity; i < array.m_usSize; ++i)
            if (array.m_pBase[i])
            {
                array.m_pBase[i] = nullptr;
                --array.m_usESize;
            }
        array.m_usSize = static_cast<unsigned short>(capacity);
    }

    auto* old = array.m_pBase;
    array.m_usMaxSize = static_cast<unsigned short>(capacity);
    array.m_pBase = nullptr;
    if (capacity)
    {
        array.m_pBase = static_cast<T**>(_NiMalloc_00aa1070(sizeof(T*) * array.m_usMaxSize));
        for (unsigned i = 0; i < array.m_usSize; ++i)
            array.m_pBase[i] = old[i];
        for (unsigned i = array.m_usSize; i < array.m_usMaxSize; ++i)
            array.m_pBase[i] = nullptr;
    }
    _NiFree_00aa10f0(old);
}
