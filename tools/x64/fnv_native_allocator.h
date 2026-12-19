#pragma once

#include <stddef.h>

// Gamebryo raw storage uses a 32-bit byte count on both Windows targets.
// Unlike NiMemObject::operator new, allocation failure returns null.
void* _NiMalloc_00aa1070(unsigned bytes);
void _NiFree_00aa10f0(void* memory);

namespace FnvMemory {
// Start the retail heap and pool layout. Allocations made before WinMain are
// tracked as system allocations and remain valid once the engine is running.
bool Initialize();
void* Allocate(size_t bytes, size_t alignment = 0) noexcept;
void* Reallocate(void* memory, size_t bytes, size_t alignment = 0) noexcept;
void Free(void* memory) noexcept;
size_t Size(const void* memory) noexcept;
int Context() noexcept;
int SetContext(int context) noexcept;
}

// Opaque to users of the PC scratch arrays. Its state is native and lives in
// the allocator, rather than pretending an x86 scratch header is usable.
class ScrapHeapBuffer {
public:
    void* Allocate(unsigned bytes, unsigned alignment);
    void Deallocate(void* memory);
    unsigned Size(const void* memory);
};
