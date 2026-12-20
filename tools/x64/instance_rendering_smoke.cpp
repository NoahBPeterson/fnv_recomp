#include <cassert>
#include <climits>
#include <cstdio>
#include <cstring>
#include <type_traits>
#include "MemoryManagerGlobals.h"
#include "fnv_native_allocator.h"
#include "BSShaderStage.h"
#include "BSInstanceRendering.h"
#include "instance_bodies.inl"

static_assert(sizeof(BSInstanceRendering) == 4, "The PC owner contains one pointer");
static_assert(!std::is_copy_constructible<BSInstanceRendering>::value, "Unique ownership");

static void* Storage(const BSInstanceRendering* owner)
{
    void* result;
    std::memcpy(&result, owner, sizeof(result));
    return result;
}

int main()
{
    const unsigned before = g_memoryManager.iSysAllocBytes;
    assert(BSStageState::maxBlendStages == 2);
    BSInstanceRendering* first = new BSInstanceRendering;
    assert(first && FnvMemory::Size(first) >= sizeof(*first));
    void* original = Storage(first);
    assert(original && FnvMemory::Size(original) == 8);
    NiD3DPass_SetMaxTextureBlendStages(7);
    BSInstanceRendering* second = new BSInstanceRendering;
    assert(second);
    void* resized = Storage(second);
    assert(resized && resized != original && FnvMemory::Size(resized) == 28);
    assert(FnvMemory::Size(original) == 8);
    std::memset(resized, 0x17, 28);
    delete first;
    assert(!FnvMemory::Size(first) && !FnvMemory::Size(original));
    assert(FnvMemory::Size(resized) == 28);
    delete second;
    assert(!FnvMemory::Size(second) && !FnvMemory::Size(resized));

    // The native allocator rounds a zero-byte request to its minimum size.
    NiD3DPass_SetMaxTextureBlendStages(0);
    {
        BSInstanceRendering empty;
        assert(FnvMemory::Size(Storage(&empty)) == 8);
    }

    // An unchecked multiply would wrap the allocation to four bytes.
    NiD3DPass_SetMaxTextureBlendStages(0x40000001);
    {
        BSInstanceRendering overflow;
        assert(!Storage(&overflow));
    }
    assert(g_memoryManager.iSysAllocBytes == before);
    std::puts("Win32 instance renderer: independent stage buffers, zero, overflow and cleanup passed.");
}
