#pragma once

#include "hkMemoryAllocator.h"

// Exact shared declarations from the retail init path; the x64 bodies are
// in fnv_native_havok_memory.cpp so tests use the same allocator as the game.
class bhkMemoryAllocator : public hkMemoryAllocator {
public:
    ~bhkMemoryAllocator() override;
    void* blockAlloc(int) override;
    void blockFree(void*, int) override;
    void getMemoryStatistics(MemoryStatistics&) override;
    int getAllocatedSize(const void*, int) override;
};

class hkMemoryRouter;

extern "C" void SetThreadLocalValue(void*);
extern "C" int hkBaseSystem_initThread(hkMemoryRouter*) noexcept;
extern "C" int hkBaseSystem_quitThread() noexcept;
hkMemoryRouter* GetMemoryRouterC68();
