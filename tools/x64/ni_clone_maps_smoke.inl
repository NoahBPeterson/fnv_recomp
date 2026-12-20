#pragma once

#include "NiCloningProcess.h"
#include "NiTPointerMap.h"

// A one-bucket policy forces a collision without depending on pointer values.
template<class A, class K, class V>
NiTMapBase<A,K,V>::NiTMapBase(unsigned n) : m_uiHashSize(n), m_ppkHashTable(new EntryType*[n]{})
{
    assert(n == 1);
    m_kItemCount.m_uiCount = 0;
}
template<class A, class K, class V>
NiTMapBase<A,K,V>::~NiTMapBase() { delete[] m_ppkHashTable; }
template<class A, class K, class V>
unsigned NiTMapBase<A,K,V>::KeyToHashIndex(K) const { return 0; }
template<class A, class K, class V>
bool NiTMapBase<A,K,V>::IsKeysEqual(K a, K b) const { return a == b; }
template<class A, class K, class V>
void NiTMapBase<A,K,V>::SetValue(EntryType* e, K k, V v) { e->m_key = k; e->m_val = v; }
template<class A, class K, class V>
void NiTMapBase<A,K,V>::ClearValue(EntryType*) {}
template<class K, class V>
NiTPointerMap<K,V>::NiTPointerMap(unsigned n) : NiTMapBase<NiTPointerAllocator<unsigned>,K,V>(n) {}
template<class K, class V>
NiTPointerMap<K,V>::~NiTPointerMap()
{
    auto* item = this->m_ppkHashTable[0];
    while (item)
    {
        auto* next = item->m_pkNext;
        DeleteItem(item);
        item = next;
    }
}
template<class K, class V>
NiTMapItem<K,V>* NiTPointerMap<K,V>::NewItem() { return new NiTMapItem<K,V>{}; }
template<class K, class V>
void NiTPointerMap<K,V>::DeleteItem(NiTMapItem<K,V>* item) { delete item; }

// Test-only one-bucket maps in the actual Win32 context layout.
CloningProcess::CloningProcess(unsigned n)
    : m_pCloneMap(new NiTPointerMap<const NiObject*, NiObject*>(1)), m_pProcessMap(new NiTPointerMap<const NiObject*, bool>(1)),
      m_eCloneCopyMode(NiObjectNET::COPY_NONE), m_cAppendChar('#')
{
    // NiObject::Clone requests 257 buckets; keep the same forced-collision
    // fixture for this call and direct test contexts alike.
    assert(n == 1 || n == 0x101);
}
struct TestContext : CloningProcess {
    TestContext() : CloningProcess(1) {}
    ~TestContext() { delete m_pCloneMap; delete m_pProcessMap; }
};
