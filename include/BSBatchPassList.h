#pragma once

// A persistent pointer list. Both the batch queues and the accumulator's
// eight geometry caches use the same storage, reset and teardown policy.
class BSBatchRenderer__PassList
{
  public:
    void* pHead;
    void* pTail;
    void* m_pCachedListItems;
    struct AllocatorData
    {
        unsigned int ItemUpdateArray;
    } Allocator;
    BSBatchRenderer__PassList() : pHead(nullptr), pTail(nullptr), m_pCachedListItems(nullptr), Allocator{} {}
    __declspec(nothrow) void ResetPassList();
    void SortList(int (__cdecl* compare)(const void*, const void*));
    void Reset()
    {
        ResetPassList();
        m_pCachedListItems = pHead;
        pHead = nullptr;
        pTail = nullptr;
        Allocator.ItemUpdateArray = 0;
    }
    // @fnv 0x00b656b0
    __declspec(nothrow) virtual ~BSBatchRenderer__PassList()
    {
        Reset();
        ResetPassList();
    }
};

#if defined(_M_IX86)
static_assert(sizeof(BSBatchRenderer__PassList) == 0x14, "Win32 persistent pass list");
#endif
