// Native Windows Bethesda and Gamebryo memory entry points. No retail image addresses.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <intrin.h>

#include "AutoMemContext.h"
#include "IMemoryHeap.h"
#include "IMemoryManagerFile.h"
#include "MEM_CONTEXT.h"
#include "MemoryManagerGlobals.h"
#include "NiFixedString.h"
#include "NiMemObject.h"
#include "fnv_native_allocator.h"

#include <algorithm>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <malloc.h>
#include <new>

MemoryManager g_memoryManager{};
__declspec(thread) int DAT_tls_field = 0x3b; // Original PC main-thread default.

// Native form of the stats record in AbstractHeap::GetHeapStats.
class MemoryHeapStats {
public:
    const char* name;
    unsigned reserved, committed;
    int allocated;
    unsigned blocks, freeBlocks;
    int freeBytes, usedBytes, minFree, maxFree;
    unsigned heapOverhead, freeListOverhead;
    int blockOverhead, unused;
    unsigned trailing;
};

namespace {
#include "fnv_native_heap.inl"

// AppMemory.cpp (0x00866770) and AppMemory_Console.cpp (0x00866e00)
// provide the pool budgets and PC context layout respectively.
constexpr unsigned kPoolSizes[] = {
    8, 12, 16, 20, 24, 28, 32, 36, 40, 44, 48, 52, 56, 64, 72, 76, 80, 92, 96,
    100, 104, 120, 128, 160, 192, 200, 208, 240, 256, 272, 288, 400, 448, 480, 508, 576, 596,
};
constexpr unsigned kPoolMiB[] = {
    6, 5, 4, 4, 8, 4, 8, 3, 2, 4, 2, 3, 1, 2, 13, 1, 3, 2, 15, 1, 4, 4, 1, 2, 2, 3, 3,
    3, 1, 2, 3, 1, 1, 4, 4, 2, 1,
};
constexpr size_t kPoolCount = sizeof(kPoolSizes) / sizeof(kPoolSizes[0]);
static_assert(kPoolCount == sizeof(kPoolMiB) / sizeof(kPoolMiB[0]));
static_assert(MEM_CONTEXT_MEM_CONTEXT_DEFAULT == 65 && MEM_CONTEXT_MEM_CONTEXT_COUNT == 66);
constexpr unsigned kDefaultContext = MEM_CONTEXT_MEM_CONTEXT_DEFAULT;

class Scratch {
    struct alignas(kAlignment) Frame {
        Frame* previous;
        size_t end;
        unsigned size;
        unsigned released;
        size_t reserved = 0;
    };
public:
    ScrapHeapBuffer handle;
    void* Allocate(unsigned bytes, size_t alignment) noexcept
    {
        if ((!pages.base && !pages.Open(kScrapReserve)) || !pages.Grow(kScrapCommit))
            return nullptr;
        if (!PowerOfTwo(alignment) || alignment < kAlignment || alignment > pages.reserved ||
            used > pages.reserved - sizeof(Frame))
            return nullptr;
        const auto base = reinterpret_cast<uintptr_t>(pages.base);
        const auto offset = AlignUp(base + used + sizeof(Frame), alignment) - base;
        if (offset >= pages.reserved || bytes > pages.reserved - offset)
            return nullptr;
        const size_t end = offset + bytes;
        if (end > pages.committed)
        {
            size_t next = std::max(pages.committed, kScrapCommit);
            while (next < end)
                next = std::min(next * 2, pages.reserved);
            if (!pages.Grow(next))
                return nullptr;
        }
        auto* p = pages.base + offset;
        tail = ::new (p - sizeof(Frame)) Frame{tail, end, bytes, false};
        used = end;
        return p;
    }
    unsigned Size(const void* p) const noexcept
    {
        const auto* frame = Find(p);
        return frame ? frame->size : 0;
    }
    bool Free(void* p) noexcept
    {
        auto* frame = Find(p);
        if (!frame)
            return false;
        frame->released = true;
        while (tail && tail->released)
            tail = tail->previous;
        used = tail ? tail->end : 0;
        if (pages.committed > kScrapCommit && used < pages.committed / 2)
            pages.Trim(std::max(kScrapCommit, pages.committed / 2));
        return true;
    }
    ~Scratch();
private:
    Frame* Find(const void* p) const noexcept
    {
        if (!InRange(p, pages.base, used))
            return nullptr;
        for (auto* frame = tail; frame; frame = frame->previous)
            if (frame + 1 == p)
                return frame->released ? nullptr : frame;
        return nullptr;
    }
    Pages pages;
    Frame* tail = nullptr;
    size_t used = 0;
};

// The heap adapter has a native vtable and only accepts pointers owned by its
// arena. No code touches the reconstructed x86 free-list or vtable storage.
class Heap final : public IMemoryHeap {
public:
    Heap(const char* name, bool bump = false) : name(name), arena(bump) {}
    const char* GetName() override { return name; }
    void* Allocate(unsigned bytes, unsigned alignment) override;
    void Deallocate(void* p, unsigned) override;
    bool ContainsBlockImpl(const void* p) override;
    void CheckHeapIntegrity() override;
    void GetHeapStats(MemoryHeapStats* stats, bool full) override;
    int OutputBucketInfo(IMemoryManagerFile*) override;
    int OutputBlockInfo(IMemoryManagerFile*, bool) override;
    unsigned Size(const void* p, unsigned) override;
    void vf10() override;
    void vf11() override;

    const char* const name;
    Arena arena;
};

struct Layout {
    Heap main{"Main Heap"}, permanent{"Static Heap", true}, files{"File Heap"};
    IMemoryHeap* heaps[3] = {&main, &permanent, &files};
    FixedPool pools[kPoolCount];
    FixedPool* bySize[kPoolSizes[kPoolCount - 1] / 4 + 1]{};

    bool Open() noexcept
    {
        if (!main.arena.Open(200 * kMiB, 85 * kMiB) ||
            !permanent.arena.Open(0x183800, 0x183800) || !files.arena.Open(64 * kMiB, 2 * kMiB))
            return false;
        for (size_t i = 0; i < kPoolCount; ++i)
        {
            pools[i].Open(kPoolSizes[i], kPoolMiB[i] * kMiB);
            bySize[kPoolSizes[i] / 4] = &pools[i];
        }
        return true;
    }

    FixedPool* PickPool(size_t rounded) const noexcept
    {
        if (rounded > kPoolSizes[kPoolCount - 1])
            return nullptr;
        const auto at = [this](size_t bytes) { return bySize[bytes / 4]; };
        if (auto* exact = at(rounded))
            return exact;
        if (rounded < 512)
        {
            auto* pool = at(AlignUp(rounded, 16));
            return !pool && rounded >= 300 ? at(AlignUp(rounded, 32)) : pool;
        }
        return rounded < 576 ? at(576) : nullptr;
    }
};

enum class Backing { System, Arena, Scratch };
struct Redirect {
    Redirect* next;
    void* address;
    void* allocation;
    size_t bytes;
    size_t alignment;
    Backing backing;
    Arena* arena;
    Scratch* scratch;
};

// SRWLOCK and the indices are statically initialized, even for code called
// during CRT construction. Nothing under this lock uses C++ global new.
struct State {
    SRWLOCK lock = SRWLOCK_INIT;
    Layout* layout = nullptr;
    Redirect* redirected[4096]{};
};
State state;
thread_local Scratch scratch;

class Lock {
public:
    Lock() { AcquireSRWLockExclusive(&state.lock); }
    ~Lock() { ReleaseSRWLockExclusive(&state.lock); }
};

Redirect** FindRedirect(const void* p) noexcept
{
    const auto key = reinterpret_cast<uintptr_t>(p) / kAlignment;
    Redirect** node = &state.redirected[(key ^ (key >> 12) ^ (key >> 24)) & 4095];
    while (*node && (*node)->address != p)
        node = &(*node)->next;
    return node;
}

void DeleteRedirect(Redirect** owner) noexcept
{
    Redirect* record = *owner;
    *owner = record->next;
    if (record->backing == Backing::System)
        std::free(record->allocation);
    else if (record->backing == Backing::Arena)
        record->arena->Free(record->allocation);
    std::free(record);
}

void* Record(void* allocation, size_t bytes, size_t alignment, Backing backing,
             Arena* arena = nullptr, Scratch* owner = nullptr) noexcept
{
    if (!allocation)
        return nullptr;
    auto* entry = static_cast<Redirect*>(std::malloc(sizeof(Redirect)));
    if (!entry)
    {
        if (backing == Backing::System)
            std::free(allocation);
        else if (backing == Backing::Arena)
            arena->Free(allocation);
        return nullptr;
    }
    void* p = reinterpret_cast<void*>(AlignUp(reinterpret_cast<uintptr_t>(allocation), alignment));
    Redirect** slot = FindRedirect(p);
    *slot = ::new (entry) Redirect{*slot, p, allocation, bytes, alignment, backing, arena, owner};
    return p;
}

void* FromSystem(size_t bytes, size_t alignment, Scratch* owner = nullptr) noexcept
{
    if (bytes > SIZE_MAX - (alignment - 1))
        return nullptr;
    void* p = Record(std::malloc(bytes + alignment - 1), bytes, alignment, Backing::System, nullptr, owner);
    if (p && bytes <= UINT_MAX - g_memoryManager.iSysAllocBytes)
        g_memoryManager.iSysAllocBytes += static_cast<unsigned>(bytes);
    return p;
}

void* FromArena(Arena& arena, size_t bytes, size_t alignment) noexcept
{
    if (alignment <= kAlignment)
        return arena.Allocate(bytes);
    if (bytes > SIZE_MAX - (alignment - 1))
        return nullptr;
    return Record(arena.Allocate(bytes + alignment - 1), bytes, alignment, Backing::Arena, &arena);
}

Heap* HeapContaining(const void* p) noexcept
{
    if (!state.layout)
        return nullptr;
    for (auto* heap : state.layout->heaps)
        if (static_cast<Heap*>(heap)->arena.Contains(p))
            return static_cast<Heap*>(heap);
    return nullptr;
}

FixedPool* PoolContaining(const void* p) noexcept
{
    if (!state.layout)
        return nullptr;
    for (auto& pool : state.layout->pools)
        if (pool.Contains(p))
            return &pool;
    return nullptr;
}

size_t LiveSize(const void* p) noexcept
{
    if (!p)
        return 0;
    if (const auto* entry = *FindRedirect(p))
        return entry->backing == Backing::Scratch ? entry->scratch->Size(p) : entry->bytes;
    if (const auto* pool = PoolContaining(p))
        return pool->Size(p);
    if (const auto* heap = HeapContaining(p))
        return heap->arena.Size(p);
    return 0;
}

void Release(void* p) noexcept
{
    if (!p)
        return;
    auto** entry = FindRedirect(p);
    if (*entry)
    {
        if ((*entry)->backing == Backing::System && (*entry)->bytes <= g_memoryManager.iSysAllocBytes)
            g_memoryManager.iSysAllocBytes -= static_cast<unsigned>((*entry)->bytes);
        if ((*entry)->backing == Backing::Scratch)
            (*entry)->scratch->Free(p);
        DeleteRedirect(entry);
    }
    else if (auto* pool = PoolContaining(p))
        pool->Free(p);
    else if (auto* heap = HeapContaining(p))
        heap->arena.Free(p);
    // Do not guess that a foreign/interior pointer belongs to the CRT heap.
}

void* Route(size_t bytes, size_t alignment) noexcept
{
    if (!PowerOfTwo(alignment) || bytes > SIZE_MAX - 4)
        return nullptr;
    const auto rounded = AlignUp(std::max(bytes, size_t{8}), 4);
    auto* layout = state.layout;
    if (!layout)
        return FromSystem(rounded, alignment);
    if (alignment <= kAlignment && g_memoryManager.bAllowPoolUse)
        if (auto* pool = layout->PickPool(rounded))
            if (void* block = pool->Allocate())
                return block;
    const int context = DAT_tls_field;
    auto* heap = context >= 0 && context < 66 ? g_memoryManager.pHeapsByContextA[context] : nullptr;
    if (heap == &layout->permanent || heap == &layout->files)
        if (void* p = FromArena(static_cast<Heap*>(heap)->arena, rounded, alignment))
            return p;
    if (void* p = FromArena(layout->main.arena, rounded, alignment))
        return p;
    // The retail OOM retry can clear world cells, IO and renderer caches.
    // Those stages still need native owners. Do not invoke their x86 views.
    return FromSystem(rounded, alignment);
}

Scratch::~Scratch()
{
    Lock lock;
    for (auto& bucket : state.redirected)
    {
        auto** current = &bucket;
        while (*current)
        {
            if ((*current)->scratch == this)
                Release((*current)->address);
            else
                current = &(*current)->next;
        }
    }
}

unsigned ReportSize(size_t bytes) noexcept { return static_cast<unsigned>(std::min(bytes, size_t{UINT_MAX})); }

void* Heap::Allocate(unsigned bytes, unsigned alignment)
{
    Lock lock;
    if (alignment && !PowerOfTwo(alignment))
        return nullptr;
    return FromArena(arena, bytes, std::max(size_t{alignment}, kAlignment));
}
void Heap::Deallocate(void* p, unsigned)
{
    Lock lock;
    const auto* entry = *FindRedirect(p);
    if (entry ? entry->arena == &arena : arena.Contains(p))
        Release(p);
}
bool Heap::ContainsBlockImpl(const void* p) { Lock lock; return arena.Contains(p); }
void Heap::CheckHeapIntegrity() { Lock lock; if (!arena.Check()) std::abort(); }
unsigned Heap::Size(const void* p, unsigned)
{
    Lock lock;
    return arena.Contains(p) ? ReportSize(LiveSize(p)) : 0;
}
void Heap::GetHeapStats(MemoryHeapStats* stats, bool full)
{
    if (!stats)
        return;
    Lock lock;
    *stats = {};
    stats->name = name;
    stats->reserved = ReportSize(arena.Reserved());
    stats->committed = ReportSize(arena.Committed());
    stats->heapOverhead = static_cast<unsigned>(sizeof(Heap));
    arena.Walk([&](size_t capacity, bool free) {
        const auto bytes = static_cast<int>(capacity);
        ++stats->blocks;
        stats->allocated += bytes;
        stats->blockOverhead += static_cast<int>(kAlignment);
        if (free)
        {
            if (!stats->freeBlocks || (full && bytes < stats->minFree))
                stats->minFree = bytes;
            stats->maxFree = std::max(bytes, stats->maxFree);
            ++stats->freeBlocks;
            stats->freeBytes += bytes;
        }
        else
            stats->usedBytes += bytes;
    });
}
int Heap::OutputBucketInfo(IMemoryManagerFile* file) { return OutputBlockInfo(file, false); }
int Heap::OutputBlockInfo(IMemoryManagerFile* file, bool full)
{
    if (!file)
        return 0;
    MemoryHeapStats stats{};
    GetHeapStats(&stats, full);
    char line[192];
    const int count = std::snprintf(line, sizeof(line), "%s: %u/%u committed, %d used in %u blocks (%u free)\n",
                                   name, stats.committed, stats.reserved, stats.usedBytes, stats.blocks, stats.freeBlocks);
    return count > 0 && count < sizeof(line) ? file->Write(line, static_cast<unsigned>(count)) : 0;
}
// No delayed-free queue is stored by the new arenas; the compatibility
// maintenance slots validate the live chain instead of accessing x86 fields.
void Heap::vf10() { CheckHeapIntegrity(); }
void Heap::vf11() { CheckHeapIntegrity(); }
} // namespace

namespace FnvMemory {
bool Initialize()
{
    Lock lock;
    if (state.layout)
        return true;
    void* storage = std::malloc(sizeof(Layout));
    if (!storage)
        return false;
    auto* layout = ::new (storage) Layout;
    if (!layout->Open())
    {
        layout->~Layout();
        std::free(storage);
        return false;
    }
    g_memoryManager.ppHeaps = layout->heaps;
    g_memoryManager.iNumHeaps = 3;
    g_memoryManager.iNumPhysicalHeaps = 0;
    g_memoryManager.pHeapsByContextA[kDefaultContext] = &layout->main;
    for (const auto context : {0, 3, 9})
        g_memoryManager.pHeapsByContextA[context] = &layout->permanent;
    g_memoryManager.pHeapsByContextA[MEM_CONTEXT_MEM_CONTEXT_BSFILE] = &layout->files;
    g_memoryManager.bAllowPoolUse = true;
    g_memoryManager.bInitialized = true;
    // Process-lifetime backing: static game/SDK objects may free memory after
    // the legacy manager destructor runs. Windows releases reservations on exit.
    state.layout = layout;
    return true;
}

void* Allocate(size_t bytes, size_t alignment) noexcept
{
    if (alignment && !PowerOfTwo(alignment))
        return nullptr;
    Lock lock;
    return Route(bytes, std::max(alignment, kAlignment));
}

void* Reallocate(void* p, size_t bytes, size_t alignment) noexcept
{
    if (alignment && !PowerOfTwo(alignment))
        return nullptr;
    Lock lock;
    if (!p)
        return Route(bytes, std::max(alignment, kAlignment));
    if (!bytes)
    {
        Release(p);
        return nullptr;
    }
    const auto old = LiveSize(p);
    if (!old)
        return nullptr;
    const auto* info = *FindRedirect(p);
    alignment = std::max({alignment, kAlignment, info ? info->alignment : kAlignment});
    void* result = Route(bytes, alignment);
    if (result)
    {
        std::memcpy(result, p, std::min(old, bytes));
        Release(p);
    }
    return result;
}

void Free(void* p) noexcept { Lock lock; Release(p); }
size_t Size(const void* p) noexcept { Lock lock; return LiveSize(p); }
int Context() noexcept { return DAT_tls_field; }
int SetContext(int context) noexcept
{
    const int previous = DAT_tls_field;
    DAT_tls_field = context;
    return previous;
}
}

MemoryManager::~MemoryManager() = default;
MemoryManager::ThreadScrapHeapMap::~ThreadScrapHeapMap() = default;
MemoryManager& MemoryManager::Instance() { return g_memoryManager; }
MemoryManager& MemoryManager::GetSingleton() { return g_memoryManager; }
void MemoryManager::Initialize() { if (!FnvMemory::Initialize()) std::abort(); }
void MemoryManager::InitializeStandard() { FnvMemory::SetContext(0); Initialize(); }
void MemoryManager::SpecifyMemoryLayout() { Initialize(); }
void* MemoryManager::Allocate(unsigned size) { return FnvMemory::Allocate(size); }
void* MemoryManager::Game_DoHeapAlloc(unsigned size) { return Allocate(size); }
void* MemoryManager::TryAndAllocate(unsigned size) { return Allocate(size); }
void* MemoryManager::Allocate(unsigned size, char* file, int line, char* function)
{
    return Allocate(size, static_cast<const char*>(file), line, static_cast<const char*>(function));
}
void* MemoryManager::Allocate(unsigned size, const char*, int, const char*) { return Allocate(size); }
void MemoryManager::Deallocate(void* p) { FnvMemory::Free(p); }
void MemoryManager::_DeallocateAlias(void* p) { Deallocate(p); }
void MemoryManager::DeallocateAlias(void* p) { Deallocate(p); }
void MemoryManager::Free(void* p) { Deallocate(p); }
void* MemoryManager::Reallocate(void* p, unsigned size) { return FnvMemory::Reallocate(p, size); }
void* MemoryManager::Reallocate(void* p, unsigned size, char*, int, char*) { return Reallocate(p, size); }
unsigned MemoryManager::Size(const void* p) { return ReportSize(FnvMemory::Size(p)); }
unsigned MemoryManager::Size(void* p) { return Size(static_cast<const void*>(p)); }
void* MemoryManager::DoSystemAllocation(unsigned size, bool)
{
    Lock lock;
    return FromSystem(std::max(size, 1u), kAlignment);
}
void MemoryManager::DoSystemDeallocation(void* p, bool) { FnvMemory::Free(p); }
IMemoryHeap* MemoryManager::GetHeapForPointer(const void* p) { Lock lock; return HeapContaining(p); }
IMemoryHeap* MemoryManager::GetHeapForPointer(void* p) { return GetHeapForPointer(static_cast<const void*>(p)); }
IMemoryHeap* MemoryManager::GetHeapForPhysicalPointer(const void*) { return nullptr; } // PC has no physical heaps.
IMemoryHeap* MemoryManager::GetHeapForPhysicalPointer(void* p) { return GetHeapForPhysicalPointer(static_cast<const void*>(p)); }
ScrapHeapBuffer* MemoryManager::GetGeneralAllocator() { return &scratch.handle; }
void* ScrapHeapBuffer::Allocate(unsigned bytes, unsigned alignment)
{
    if (alignment && !PowerOfTwo(alignment))
        return nullptr;
    auto& owner = scratch;
    if (this != &owner.handle)
        return nullptr;
    Lock lock;
    const size_t align = std::max(kAlignment, size_t{alignment});
    bytes = std::max(bytes, 1u);
    if (void* p = owner.Allocate(bytes, align))
    {
        if (Record(p, bytes, align, Backing::Scratch, nullptr, &owner))
            return p;
        owner.Free(p);
    }
    return FromSystem(bytes, align, &owner);
}
void ScrapHeapBuffer::Deallocate(void* p)
{
    Lock lock;
    if (const auto* entry = *FindRedirect(p); entry && entry->scratch && &entry->scratch->handle == this)
        Release(p);
}
unsigned ScrapHeapBuffer::Size(const void* p)
{
    Lock lock;
    const auto* entry = *FindRedirect(p);
    return entry && entry->scratch && &entry->scratch->handle == this ? ReportSize(LiveSize(p)) : 0;
}

IMemoryHeap::~IMemoryHeap() = default;
void IMemoryHeap::vf11() {} // The base interface's optional maintenance slot.

AutoMemContext::AutoMemContext() : AutoMemContext(MEM_CONTEXT_MEM_CONTEXT_HAVOK) {}
AutoMemContext::AutoMemContext(int context) : iOldMemContext(static_cast<MEM_CONTEXT>(FnvMemory::SetContext(context))) {}
AutoMemContext::AutoMemContext(int context, bool, const char*, int) : AutoMemContext(context) {}
AutoMemContext::AutoMemContext(MEM_CONTEXT context, bool, const char*, int) : AutoMemContext(static_cast<int>(context)) {}
AutoMemContext::AutoMemContext(MEM_CONTEXT context, bool, const char*, unsigned) : AutoMemContext(static_cast<int>(context)) {}
AutoMemContext::~AutoMemContext() { Leave(); }
void AutoMemContext::Enter(int context, bool, char*, int) { iOldMemContext = static_cast<MEM_CONTEXT>(FnvMemory::SetContext(context)); }
void AutoMemContext::Leave() { FnvMemory::SetContext(iOldMemContext); }

namespace {
void* AllocateObject(size_t bytes)
{
    if (auto* p = FnvMemory::Allocate(bytes))
        return p;
    throw std::bad_alloc();
}
}

void* NiFixedString::operator new(size_t bytes) { return AllocateObject(bytes); }
void NiFixedString::operator delete(void* p) { FnvMemory::Free(p); }
void NiFixedString::operator delete(void* p, size_t) { FnvMemory::Free(p); }

void* NiMemObject::operator new(size_t bytes) { return AllocateObject(bytes); }
void* NiMemObject::operator new[](size_t bytes) { return AllocateObject(bytes); }
void NiMemObject::operator delete(void* p, size_t) { FnvMemory::Free(p); }
void NiMemObject::operator delete[](void* p, size_t) { FnvMemory::Free(p); }

// Unambiguous Gamebryo entry point spellings recovered at 0x00aa1070,
// 0x00aa10b0 and 0x00aa10f0; do not route an integer that held a PC pointer.
void* NiMalloc(unsigned bytes) { return FnvMemory::Allocate(bytes); }
void* _NiMalloc(unsigned bytes) { return FnvMemory::Allocate(bytes); }
void* NiAlignedAlloc(unsigned bytes, unsigned align) { return FnvMemory::Allocate(bytes, align); }
void NiFree(void* p) { FnvMemory::Free(p); }
void _NiFree(void* p) { FnvMemory::Free(p); }
// The raw storage pair is also called by the scene, menu and animation units.
// Keep these distinct from the throwing, sized NiMemObject operators.
void* _NiMalloc_00aa1070(unsigned bytes) { return NiMalloc(bytes); }
void _NiFree_00aa10f0(void* p) { NiFree(p); }
void* FUN_00aa1420(unsigned bytes) { return FnvMemory::Allocate(bytes); }
void FUN_00aa1460(void* p, unsigned) { FnvMemory::Free(p); }
#if SIZE_MAX > UINT_MAX
// On Win32 size_t is already unsigned, so these are not distinct overloads.
void* _NiMalloc(size_t bytes) { return FnvMemory::Allocate(bytes); }
void FUN_00aa1460(void* p, size_t) { FnvMemory::Free(p); }
#endif

// Some accepted translation units inferred C rather than C++ linkage for
// these calls. Point both symbols at the same typed implementation.
extern "C" void* fnv_native_ni_malloc(unsigned bytes) { return FnvMemory::Allocate(bytes); }
extern "C" void fnv_native_ni_free(void* p) { FnvMemory::Free(p); }
extern "C" void fnv_native_ni_delete(void* p, unsigned) { FnvMemory::Free(p); }
#pragma comment(linker, "/alternatename:NiMalloc=fnv_native_ni_malloc")
#pragma comment(linker, "/alternatename:_NiMalloc=fnv_native_ni_malloc")
#pragma comment(linker, "/alternatename:_NiMalloc_00aa1070=fnv_native_ni_malloc")
#pragma comment(linker, "/alternatename:Object_DispatchCommandFour=fnv_native_ni_malloc")
#pragma comment(linker, "/alternatename:NiFree=fnv_native_ni_free")
#pragma comment(linker, "/alternatename:_NiFree=fnv_native_ni_free")
#pragma comment(linker, "/alternatename:_NiFreeAlias=fnv_native_ni_free")
#pragma comment(linker, "/alternatename:_NiFree_00aa10f0=fnv_native_ni_free")
#pragma comment(linker, "/alternatename:FUN_00aa1460=fnv_native_ni_delete")
// Only the original C++ int TLS symbols are storage aliases. Any independently
// reconstructed TLS view remains to be retargeted with its callers.
#pragma comment(linker, "/alternatename:?g_tlsMemContext@@3HA=?DAT_tls_field@@3HA")
