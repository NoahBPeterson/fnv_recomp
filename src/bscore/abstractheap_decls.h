// bscore/abstractheap_decls.h: block helpers, logging and platform imports
#ifndef ABSTRACTHEAP_DECLS_H
#define ABSTRACTHEAP_DECLS_H

#include <stddef.h>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "../../include/AbstractHeap.h"

class MemoryHeapType;
class MemoryBlockHeader
{
  public:
    MemoryBlockHeader* m_pPreviousBlock;
    unsigned int m_uiSizeAndFlags;
    __forceinline unsigned int GetSize()
    {
        return m_uiSizeAndFlags & 0x0fffffff;
    }
    __forceinline unsigned int GetTotalSize()
    {
        unsigned int size = GetSize();
        return size + sizeof(MemoryBlockHeader);
    }
    __forceinline void SetSize(unsigned int size)
    {
        m_uiSizeAndFlags = size | (m_uiSizeAndFlags & 0xf0000000);
    }
    __forceinline bool IsDecommitted()
    {
        return (m_uiSizeAndFlags & 0x20000000) != 0;
    }
    __forceinline void SetDecommitted(bool value)
    {
        if (value)
            m_uiSizeAndFlags |= 0x20000000;
        else
            m_uiSizeAndFlags &= ~0x20000000;
    }
    __forceinline void SetPrevious(MemoryBlockHeader* previous)
    {
        m_pPreviousBlock = previous;
    }
    void SetFlags(unsigned int, MemoryHeapType*);
    __forceinline void SetFree(bool value)
    {
        if (value)
            m_uiSizeAndFlags |= 0x40000000;
        else
            m_uiSizeAndFlags &= ~0x40000000;
    }
    __forceinline bool IsFree()
    {
        return (m_uiSizeAndFlags & 0x40000000) != 0;
    }
    __forceinline MemoryBlockHeader* GetPrevious()
    {
        return m_pPreviousBlock;
    }
    __forceinline MemoryBlockHeader* GetNext()
    {
        unsigned int size = GetSize();
        return (MemoryBlockHeader*)((char*)this + size + sizeof(MemoryBlockHeader));
    }
};
class HeapFreeBlock : public MemoryBlockHeader
{
  public:
    HeapFreeBlock* m_pNextFree;
    HeapFreeBlock* m_pPrevFree;
    __forceinline void SetNextFree(HeapFreeBlock* block)
    {
        m_pNextFree = block;
    }
    __forceinline void SetPrevFree(HeapFreeBlock* block)
    {
        m_pPrevFree = block;
    }
    void RemoveFromFreeList();
};

class AbstractHeapLogger;
extern AbstractHeapLogger* DAT_011f6388;
class AbstractHeapLogger
{
  public:
    static __forceinline AbstractHeapLogger* Get()
    {
        return DAT_011f6388;
    }
    virtual void vfn_00();
    virtual void vfn_04();
    virtual void vfn_08();
    virtual void vfn_0c();
    virtual void vfn_10();
    virtual void vfn_14(int, const char*, int, int, int);
};
__forceinline bool AbstractHeapHasLog()
{
    return DAT_011f6388 != 0;
}
extern "C"
{
    extern void(__stdcall* fnv_EnterCriticalSection)(void*);
    extern void(__stdcall* fnv_LeaveCriticalSection)(void*);
}

// Keep VC9's typedef check for the matching build; check the native layout too.
#if defined(_MSC_VER) && _MSC_VER < 1600
#define FNV_HEAP_CHECK(name, condition) typedef char name[(condition) ? 1 : -1]
#else
#define FNV_HEAP_CHECK(name, condition) static_assert((condition), #condition)
#endif
FNV_HEAP_CHECK(heap_header, sizeof(MemoryBlockHeader) == 2 * sizeof(void*));
FNV_HEAP_CHECK(heap_size_flags, offsetof(MemoryBlockHeader, m_uiSizeAndFlags) == sizeof(void*));
FNV_HEAP_CHECK(heap_tail, offsetof(AbstractHeap, pBlockTail) == (sizeof(void*) == 4 ? 0x3c : 0x58));
FNV_HEAP_CHECK(heap_free_block, sizeof(HeapFreeBlock) == 4 * sizeof(void*));
FNV_HEAP_CHECK(heap_free_list, sizeof(HeapFreeList) == 2 * sizeof(void*));
FNV_HEAP_CHECK(heap_block_list, sizeof(HeapBlockList) == 2 * sizeof(void*));
FNV_HEAP_CHECK(heap_small, offsetof(AbstractHeap, pSmallFreeList) == (sizeof(void*) == 4 ? 0x44 : 0x68));
FNV_HEAP_CHECK(heap_large, offsetof(AbstractHeap, LargeFreeList) == (sizeof(void*) == 4 ? 0x2048 : 0x4070));
FNV_HEAP_CHECK(heap_buckets, offsetof(AbstractHeap, pSubBuckets) == (sizeof(void*) == 4 ? 0x2058 : 0x4090));
FNV_HEAP_CHECK(heap_lock, offsetof(AbstractHeap, CriticalSectionO) == (sizeof(void*) == 4 ? 0x20d8 : 0x4190));
FNV_HEAP_CHECK(heap_lock_storage, sizeof(((AbstractHeap*)0)->CriticalSectionO) == sizeof(CRITICAL_SECTION));
#undef FNV_HEAP_CHECK
#endif
