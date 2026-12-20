#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <thread>
#include "NiTPointerMap.h"

#if !defined(_M_IX86) || defined(NDEBUG)
#error Requires Win32 with assertions enabled.
#endif

// Isolate the final map and lock fields from the rest of the scene graph.
// Keys are borrowed by address, and no virtual object operations are needed.
class NiAVObject { public: unsigned marker; };
class BSShaderAccumulator
{
public:
    BSShaderAccumulator();
    ~BSShaderAccumulator();
    virtual bool AddShared(NiAVObject*);
    virtual void ClearSharedMap();
    unsigned char prefix[0x1b4 - sizeof(void*)];
#include "room_fields.inl"
};
static_assert(offsetof(BSShaderAccumulator, kRoomSharedMap) == 0x1b4);
static_assert(offsetof(BSShaderAccumulator, BSCPSharedCrit) == 0x200);
static_assert(sizeof(BSShaderAccumulator) == 0x280);
static_assert(sizeof(CRITICAL_SECTION) <= sizeof(BSShaderAccumulator::BSCPSharedCrit));
static_assert(alignof(CRITICAL_SECTION) <= alignof(BSShaderAccumulator));

static CRITICAL_SECTION* SharedRoomLock(BSShaderAccumulator& owner)
{
    return reinterpret_cast<CRITICAL_SECTION*>(owner.BSCPSharedCrit);
}

#include "accumulator_rooms.inl"

BSShaderAccumulator::BSShaderAccumulator() : kRoomSharedMap(37)
{
    InitializeCriticalSection(SharedRoomLock(*this));
}
BSShaderAccumulator::~BSShaderAccumulator()
{
    DeleteCriticalSection(SharedRoomLock(*this));
}

static void CheckEmpty(const SharedRoomMap& map)
{
    assert(map.m_uiHashSize == 37 && map.m_kItemCount.m_uiCount == 0);
    for (unsigned i = 0; i < 37; ++i)
        assert(!map.m_ppkHashTable[i]);
}

static void CheckRooms(NiAVObject* keys)
{
    void* table;
    {
        BSShaderAccumulator accumulator;
        auto& map = accumulator.kRoomSharedMap;
        table = map.m_ppkHashTable;
        assert(FnvMemory::Size(table) >= 37 * sizeof(void*));
        CheckEmpty(map);
        unsigned slot = reinterpret_cast<uintptr_t>(keys) % 37;
        assert(map.KeyToHashIndex(keys) == slot && map.KeyToHashIndex(keys + 37) == slot);
        assert(accumulator.AddShared(keys));
        assert(accumulator.AddShared(keys + 37));
        auto* collision = map.m_ppkHashTable[slot];
        assert(collision->m_key == keys + 37 && collision->m_pkNext->m_key == keys);
        assert(collision->m_val && collision->m_pkNext->m_val);
        assert(!accumulator.AddShared(keys));
        map.SetAt(keys + 37, false);
        assert(!accumulator.AddShared(keys + 37) && !collision->m_val);
        assert(accumulator.AddShared(nullptr) && !accumulator.AddShared(nullptr));
        assert(map.m_kItemCount.m_uiCount == 3);
        accumulator.ClearSharedMap();
        accumulator.ClearSharedMap();
        CheckEmpty(map);
        assert(map.m_ppkHashTable == table);

        std::thread workers[4];
        std::atomic<unsigned> inserted{0};
        for (auto& worker : workers)
            worker = std::thread([&] {
                for (unsigned i = 0; i < 1000; ++i)
                    if (accumulator.AddShared(keys + (i % 4)))
                        ++inserted;
            });
        for (auto& worker : workers)
            worker.join();
        assert(inserted == 4 && map.m_kItemCount.m_uiCount == 4);
        // Leave the map populated for destruction.
    }
    assert(!FnvMemory::Size(table));
}

int main()
{
    assert(FnvMemory::Initialize());
    NiAVObject keys[38]{};
    NiTPointerAllocator<unsigned> pool;
    void* slots[4];
    for (void*& slot : slots)
        slot = pool.Allocate();
    for (void* slot : slots)
        pool.Deallocate(slot);
    for (unsigned cycle = 0; cycle < 3; ++cycle)
        CheckRooms(keys);
    SharedRoomBase* heap = new SharedRoomMap(37);
    heap->SetAt(keys, true);
    delete heap;
    // The same four nodes must all be back in the shared pool, exactly once.
    void* released[4];
    for (void*& slot : released)
        slot = pool.Allocate();
    for (void* slot : slots)
    {
        int matches = 0;
        for (void* actual : released)
            matches += actual == slot;
        assert(matches == 1);
    }
    for (void* slot : released)
        pool.Deallocate(slot);
    for (unsigned badSize : {0u, UINT_MAX})
    {
        try { SharedRoomMap invalid(badSize); assert(false); }
        catch (const std::bad_alloc&) {}
    }
    std::puts("Win32 shared room map: collisions, existing false, concurrent adds, clear, pool and teardown passed");
}
