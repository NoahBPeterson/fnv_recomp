#pragma once

#include <stddef.h>
#include <limits.h>
#if defined(_WIN64)
#include <new>
#endif

// Allocation operators receive size_t, but the engine accepts unsigned byte
// counts. Check the boundary before converting, including array requests.
static __forceinline unsigned AudioHeapBytes(size_t bytes)
{
#if defined(_WIN64)
    if (bytes > UINT_MAX)
        throw std::bad_alloc();
#endif
    return static_cast<unsigned>(bytes);
}
