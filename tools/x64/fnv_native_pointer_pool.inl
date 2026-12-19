#include <cstring>
#include <mutex>
#include <new>
#include "NiTPointerAllocator.h"

namespace {
// 0x0043a080: each block contributes all but its header to the free
// list. Slots are three native pointer words, so the same pool can
// hold either a Gamebryo list node or a pointer-map node.
struct PointerPool
{
    static constexpr unsigned kBlockSize = 2048;
    struct alignas(void*) Slot { unsigned char storage[3 * sizeof(void*)]; };
    struct Block { Block* previous; Slot slots[kBlockSize - 1]; };
    struct Link { Link* next; void* data; };

    std::mutex lock;
    Block* blocks = nullptr;
    Link* free = nullptr;

    ~PointerPool()
    {
        while (blocks)
        {
            auto* last = blocks;
            blocks = last->previous;
            delete last;
        }
    }

    void Grow()
    {
        blocks = new Block{blocks, {}};
        for (unsigned i = kBlockSize - 1; i != 0; --i)
            ReturnSlot(blocks->slots[i - 1].storage);
    }

    void* Allocate()
    {
        const std::lock_guard<std::mutex> guard(lock);
        if (!free)
            Grow();
        auto* item = free;
        free = item->next;
        std::memset(static_cast<void*>(item), 0, sizeof(Slot));
        return item;
    }

    void Deallocate(void* item)
    {
        const std::lock_guard<std::mutex> guard(lock);
        ReturnSlot(item);
    }

    void DeallocateChain(void* item)
    {
        if (!item)
            return;
        // PC 0xb63e90 holds the pool lock across the whole chain and
        // re-enters it for each return. Use one shared lock scope here.
        const std::lock_guard<std::mutex> guard(lock);
        do
        {
            void* next;
            std::memcpy(&next, item, sizeof(next));
            ReturnSlot(item);
            item = next;
        } while (item);
    }

private:
    void ReturnSlot(void* item)
    {
        // Deallocate (0x45cee0) clears the second word, not the payload.
        free = ::new (item) Link{free, nullptr};
    }
};

PointerPool& FormPointerPool()
{
    static PointerPool pool;
    return pool;
}

// Start the pool before runtime-created static maps so their destructors
// can still return nodes at shutdown. Blocks remain lazily allocated.
[[maybe_unused]] PointerPool& startupPool = FormPointerPool();
}

template<> void* NiTPointerAllocator<unsigned>::Allocate() { return FormPointerPool().Allocate(); }
template<> void NiTPointerAllocator<unsigned>::Deallocate(void* item) { FormPointerPool().Deallocate(item); }
template<> void NiTPointerAllocator<unsigned>::DeallocateChain(void* first) { FormPointerPool().DeallocateChain(first); }
