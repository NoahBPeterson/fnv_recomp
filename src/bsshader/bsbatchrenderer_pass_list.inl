#include <cstring>
#include "../../include/NiTPointerAllocator.h"

// @fnv 0x00b63e90
// BSTPersistentList::CleanUnusedNodes. Keep the live range and count;
// RemoveAll moves that range into the cache separately.
__declspec(nothrow) void BSBatchRenderer__PassList::ResetPassList()
{
    if (m_pCachedListItems)
    {
        NiTPointerAllocator<unsigned> allocator;
        allocator.DeallocateChain(m_pCachedListItems);
        m_pCachedListItems = nullptr;
    }
    if (pTail)
    {
        // Several pass types share this list. Only the next link changes.
        void* next = nullptr;
        std::memcpy(pTail, &next, sizeof(next));
    }
}
