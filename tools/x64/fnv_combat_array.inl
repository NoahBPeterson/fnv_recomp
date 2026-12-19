#pragma once
#include "BSSimpleArray.h"
#include "fnv_native_allocator.h"
#include <limits>
#include <new>

namespace FnvCombat {
template<class T>
T* Storage(unsigned count)
{
    if (!count || count > (std::numeric_limits<size_t>::max)() / sizeof(T))
        throw std::bad_alloc();
    void* storage = FnvMemory::Allocate(sizeof(T) * count, alignof(T));
    if (!storage)
        throw std::bad_alloc();
    return static_cast<T*>(storage);
}
}

// For trivial, non-owning entries only. No compiler-sized
// integer is used for the game count, only for the resulting byte length.
template<class T, unsigned N>
BSSimpleArray<T,N>::BSSimpleArray() : pBuffer(nullptr), iSize(0), SimpleArrayStorage(0) {}

template<class T, unsigned N>
BSSimpleArray<T,N>::~BSSimpleArray() { _Deallocate(pBuffer); }

template<class T, unsigned N>
T* BSSimpleArray<T,N>::_Allocate(unsigned n)
{
    return n ? FnvCombat::Storage<T>(n) : nullptr;
}

template<class T, unsigned N>
void BSSimpleArray<T,N>::_Deallocate(T* p) { FnvMemory::Free(p); }

template<class T, unsigned N>
T* BSSimpleArray<T,N>::_Reallocate(T* p, unsigned n)
{
    if (!n) {
        _Deallocate(p);
        return nullptr;
    }
    if (n > (std::numeric_limits<size_t>::max)() / sizeof(T))
        throw std::bad_alloc();
    void* storage = FnvMemory::Reallocate(p, sizeof(T) * n, alignof(T));
    if (!storage)
        throw std::bad_alloc();
    return static_cast<T*>(storage);
}
