#pragma once
#include "BSSimpleArray.h"
#include "fnv_native_allocator.h"
#include <new>

// Pre-V5 NVEX conversion uses signed indices. The PC array at 0106b0dc
// has the same three allocation slots as 01016024, but its own destructor.
template <>
int* BSSimpleArray<int>::_Allocate(unsigned int count)
{
    return static_cast<int*>(::operator new(count * sizeof(int)));
}

template <>
void BSSimpleArray<int>::_Deallocate(int* items)
{
    ::operator delete(items);
}

template <>
int* BSSimpleArray<int>::_Reallocate(int* items, unsigned int count)
{
    return static_cast<int*>(FnvMemory::Reallocate(items, count * sizeof(int)));
}

template <>
void BSSimpleArray<int>::Clear(bool freeBuffer)
{
    if (pBuffer && freeBuffer)
    {
        _Deallocate(pBuffer);
        pBuffer = nullptr;
        SimpleArrayStorage = 0;
    }
    iSize = 0;
}

template <>
unsigned int BSSimpleArray<int>::Add(int& value)
{
    if (iSize == SimpleArrayStorage)
    {
        const unsigned int capacity = SimpleArrayStorage;
        const unsigned int next = capacity == 0 ? 4 : capacity + (capacity > 1024 ? 1024 : capacity);
        pBuffer = capacity ? _Reallocate(pBuffer, next) : _Allocate(next);
        SimpleArrayStorage = next;
    }
    const unsigned int index = iSize++;
    ::new (pBuffer + index) int(value);
    return index;
}
