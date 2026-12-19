// One owner for the game's ordinary allocations. On PC both forms of new
// go through 00401000, and both unsized deletes go through 00401030.
// Gamebryo class allocators, Havok, and placement new have separate contracts.
#include "fnv_native_allocator.h"
#include <new>

void* __cdecl operator new(size_t bytes)
{
    for (;;)
    {
        if (void* p = FnvMemory::Allocate(bytes))
            return p;
        // The engine lock has been released before invoking user code.
        const auto handler = std::get_new_handler();
        if (!handler)
            throw std::bad_alloc();
        handler();
    }
}

void* __cdecl operator new[](size_t bytes)
{
    return ::operator new(bytes);
}

void __cdecl operator delete(void* p) noexcept
{
    FnvMemory::Free(p);
}

void __cdecl operator delete[](void* p) noexcept
{
    ::operator delete(p);
}

// The reconstructed callers of 00401030 use both linkage conventions.
// Only the single-pointer, void-returning global functions are equivalent.
void __cdecl Deallocate(void* p) { ::operator delete(p); }
void __cdecl _Deallocate(void* p) { ::operator delete(p); }

namespace FnvLegacyC {
extern "C" void __cdecl Deallocate(void* p) { ::operator delete(p); }
extern "C" void __cdecl _Deallocate(void* p) { ::operator delete(p); }
}
