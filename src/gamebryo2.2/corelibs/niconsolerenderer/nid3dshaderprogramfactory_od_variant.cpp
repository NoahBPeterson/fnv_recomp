
#include "../../../../include/NiD3DProgramMaps.inl"

#include "../../../../include/RecursiveSpinLock.h"
extern RecursiveSpinLock g_011c5f80;
template <class T> struct PoolAllocatorBase
{
    struct LinkedListEntry
    {
        LinkedListEntry* m_pkNext;
        int m_iData;
    };
    static LinkedListEntry* ms_pFreeList;
};
struct FUN_0045cee0_shell
{
    void __thiscall NiTPointerAllocator_unsigned_int_Deallocate(void*);
};
// @fnv 0x0045cee0
// src: XBOX_PDB 0x0045cee0
// pdb: NiTPointerAllocator<unsigned int>::Deallocate | TES.obj | retail, call graph (shared callers), medium
// pdb params: pkDel
// pdb locals: pDel
void __thiscall FUN_0045cee0_shell::NiTPointerAllocator_unsigned_int_Deallocate(void* pkItem)
{
    g_011c5f80.Lock(0);
    PoolAllocatorBase<unsigned int>::LinkedListEntry* pkNode =
        (PoolAllocatorBase<unsigned int>::LinkedListEntry*)pkItem;
    pkNode->m_iData = 0;
    pkNode->m_pkNext = PoolAllocatorBase<unsigned int>::ms_pFreeList;
    PoolAllocatorBase<unsigned int>::ms_pFreeList = pkNode;
    g_011c5f80.Unlock();
}
