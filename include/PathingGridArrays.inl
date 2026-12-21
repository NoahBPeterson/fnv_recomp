#pragma once
#include "PathingLOSGrid.h"
#include "fnv_native_allocator.h"
#include <new>

// PC 01016024, 0106cf0c and 0106cef8 use ordinary new/delete and the game
// reallocator. These slots hold scalars or raw pointers, not owning handles.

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

template <>
PathingLOSGridCell** BSSimpleArray<PathingLOSGridCell*>::_Allocate(unsigned int count)
{
    return static_cast<PathingLOSGridCell**>(::operator new(count * sizeof(PathingLOSGridCell*)));
}

template <>
void BSSimpleArray<PathingLOSGridCell*>::_Deallocate(PathingLOSGridCell** items)
{
    ::operator delete(items);
}

template <>
PathingLOSGridCell** BSSimpleArray<PathingLOSGridCell*>::_Reallocate(PathingLOSGridCell** items, unsigned int count)
{
    return static_cast<PathingLOSGridCell**>(FnvMemory::Reallocate(items, count * sizeof(PathingLOSGridCell*)));
}

// 008454f0: the grid destructor, not the array, deletes the cells.
template <>
void BSSimpleArray<PathingLOSGridCell*>::Clear(bool freeBuffer)
{
    if (pBuffer && freeBuffer)
    {
        _Deallocate(pBuffer);
        pBuffer = nullptr;
        SimpleArrayStorage = 0;
    }
    iSize = 0;
}

// 0042fc00: only a full array can use the in-place reallocator.
template <>
void BSSimpleArray<PathingLOSGridCell*>::ReallocateStorage(unsigned int capacity, unsigned int preserve)
{
    if (pBuffer && iSize == SimpleArrayStorage)
        pBuffer = _Reallocate(pBuffer, capacity);
    else
    {
        PathingLOSGridCell** next = _Allocate(capacity);
        if (pBuffer)
        {
            for (unsigned int i = 0; i < preserve; ++i)
                next[i] = pBuffer[i];
            _Deallocate(pBuffer);
        }
        pBuffer = next;
    }
}

// 0084b5c0: exact reserve after Clear(false), including a shrink.
template <>
void BSSimpleArray<PathingLOSGridCell*>::GrowCapacity(unsigned int capacity)
{
    if (capacity == SimpleArrayStorage)
        return;
    if (iSize > capacity)
        iSize = capacity;
    ReallocateStorage(capacity, iSize);
    SimpleArrayStorage = capacity;
}

// 006f2290: uninitialized pointer slots are filled immediately by LoadGame.
template <>
void BSSimpleArray<PathingLOSGridCell*>::SetSize(unsigned int count, bool shrink)
{
    if (!count)
        Clear(shrink);
    else
    {
        if (count > SimpleArrayStorage || (count < iSize && shrink && count <= (SimpleArrayStorage >> 2)))
            GrowCapacity(count);
        iSize = count;
    }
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
