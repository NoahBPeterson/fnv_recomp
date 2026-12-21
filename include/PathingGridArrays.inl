#pragma once
#include "BSSimpleArray.h"
#include "fnv_native_allocator.h"
#include <new>

// Included once by PathingLOSGridMap. Only these two scalar arrays have
// this policy; in particular NavMeshPtr arrays have to release their handles.
// PC 01016024 and 0106cf0c use ordinary new/delete and the game reallocator.

template <>
unsigned int* BSSimpleArray<unsigned int>::_Allocate(unsigned int count)
{
    return static_cast<unsigned int*>(::operator new(count * sizeof(unsigned int)));
}

template <>
void BSSimpleArray<unsigned int>::_Deallocate(unsigned int* items)
{
    ::operator delete(items);
}

template <>
unsigned int* BSSimpleArray<unsigned int>::_Reallocate(unsigned int* items, unsigned int count)
{
    return static_cast<unsigned int*>(FnvMemory::Reallocate(items, count * sizeof(unsigned int)));
}

// 008454f0: 0072ba80 has no element destructor for this scalar type.
template <>
void BSSimpleArray<unsigned int>::Clear(bool freeBuffer)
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
signed char* BSSimpleArray<signed char>::_Allocate(unsigned int count)
{
    return static_cast<signed char*>(::operator new(count * sizeof(signed char)));
}

template <>
void BSSimpleArray<signed char>::_Deallocate(signed char* items)
{
    ::operator delete(items);
}

template <>
signed char* BSSimpleArray<signed char>::_Reallocate(signed char* items, unsigned int count)
{
    return static_cast<signed char*>(FnvMemory::Reallocate(items, count * sizeof(signed char)));
}

// 008454f0: 0072ba80 has no element destructor for this scalar type.
template <>
void BSSimpleArray<signed char>::Clear(bool freeBuffer)
{
    if (pBuffer && freeBuffer)
    {
        _Deallocate(pBuffer);
        pBuffer = nullptr;
        SimpleArrayStorage = 0;
    }
    iSize = 0;
}

// 007cb2e0 calls 00761540, followed by scalar placement and assignment.
template <>
unsigned int BSSimpleArray<unsigned int>::Add(unsigned int& value)
{
    if (iSize == SimpleArrayStorage)
    {
        const unsigned int capacity = SimpleArrayStorage;
        const unsigned int next = capacity == 0 ? 4 : capacity + (capacity > 1024 ? 1024 : capacity);
        pBuffer = capacity ? _Reallocate(pBuffer, next) : _Allocate(next);
        SimpleArrayStorage = next;
    }
    unsigned int index = iSize++;
    ::new (pBuffer + index) unsigned int(value);
    return index;
}

// 006e1280 performs placement default-initialization, not zero-fill.
template <>
void BSSimpleArray<signed char>::InitializeItems(signed char* items, unsigned int count)
{
    for (unsigned int i = 0; i < count; ++i)
        ::new (items + i) signed char;
}

template <>
void BSSimpleArray<signed char>::ReleaseElements(signed char* items, unsigned int count)
{
    using Score = signed char;
    for (unsigned int i = 0; i < count; ++i)
        items[i].~Score();
}
