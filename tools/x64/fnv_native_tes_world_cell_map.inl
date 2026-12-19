// The world map stores CELLs, not REFRs. Keep its key's packed X/Y
// coordinate and use the existing Gamebryo pointer-node pool.
#include <new>
#include "fnv_native_allocator.h"

using WorldCellItem = NiTMapItem<unsigned, TESObjectCELL*>;
using WorldCellMapBase = NiTMapBase<NiTPointerAllocator<unsigned>, unsigned, TESObjectCELL*>;
using WorldCellMap = NiTPointerMap<unsigned, TESObjectCELL*>;

template<> WorldCellMapBase::NiTMapBase(unsigned buckets)
    : m_uiHashSize(buckets), m_ppkHashTable(nullptr), m_kItemCount{}
{
    const size_t bytes = size_t(buckets) * sizeof *m_ppkHashTable;
    if (!bytes)
        return;
    m_ppkHashTable = static_cast<WorldCellItem**>(FnvMemory::Allocate(bytes, alignof(WorldCellItem*)));
    if (!m_ppkHashTable)
        throw std::bad_alloc();
    memset(m_ppkHashTable, 0, bytes);
}
template<> WorldCellMapBase::~NiTMapBase() { FnvMemory::Free(m_ppkHashTable); }
template<> unsigned WorldCellMapBase::KeyToHashIndex(unsigned key) const { return key % m_uiHashSize; }
template<> bool WorldCellMapBase::IsKeysEqual(unsigned a, unsigned b) const { return a == b; }
template<> void WorldCellMapBase::SetValue(WorldCellItem* node, unsigned key, TESObjectCELL* cell)
{
    node->m_key = key;
    node->m_val = cell;
}
template<> void WorldCellMapBase::ClearValue(WorldCellItem*) {} // No owned key or value.
template<> WorldCellMap::NiTPointerMap(unsigned buckets) : WorldCellMapBase(buckets) {}
template<> WorldCellMap::~NiTPointerMap() { RemoveAll(); }
template<> WorldCellItem* WorldCellMap::NewItem()
{
    static_assert(sizeof(WorldCellItem) <= 3 * sizeof(void*), "CELL map node fits pointer pool");
    return ::new (m_kItemCount.Allocate()) WorldCellItem{};
}
template<> void WorldCellMap::DeleteItem(WorldCellItem* node)
{
    node->~WorldCellItem();
    m_kItemCount.Deallocate(node);
}

template<> unsigned WorldCellMapBase::GetCount() const { return m_kItemCount.m_uiCount; }
template<> bool WorldCellMapBase::GetAt(unsigned key, TESObjectCELL*& cell) const
{
    if (!m_uiHashSize)
        return false;
    for (auto* node = m_ppkHashTable[KeyToHashIndex(key)]; node; node = node->m_pkNext)
        if (IsKeysEqual(key, node->m_key))
        {
            cell = node->m_val;
            return true;
        }
    return false;
}
template<> void WorldCellMapBase::SetAt(unsigned key, TESObjectCELL* cell)
{
    if (!m_uiHashSize)
        return;
    auto*& head = m_ppkHashTable[KeyToHashIndex(key)];
    for (auto* node = head; node; node = node->m_pkNext)
        if (IsKeysEqual(key, node->m_key))
        {
            node->m_val = cell;
            return;
        }
    auto* node = NewItem();
    SetValue(node, key, cell);
    node->m_pkNext = head;
    head = node;
    ++m_kItemCount.m_uiCount;
}
template<> bool WorldCellMapBase::RemoveAt(unsigned key)
{
    if (!m_uiHashSize)
        return false;
    auto** link = &m_ppkHashTable[KeyToHashIndex(key)];
    while (auto* node = *link)
    {
        if (IsKeysEqual(key, node->m_key))
        {
            *link = node->m_pkNext;
            DeleteItem(node);
            --m_kItemCount.m_uiCount;
            return true;
        }
        link = &node->m_pkNext;
    }
    return false;
}
template<> void WorldCellMapBase::RemoveAll()
{
    if (!m_kItemCount.m_uiCount)
        return;
    for (unsigned i = 0; i < m_uiHashSize; ++i)
        while (auto* node = m_ppkHashTable[i])
        {
            m_ppkHashTable[i] = node->m_pkNext;
            DeleteItem(node);
        }
    m_kItemCount.m_uiCount = 0;
}
template<> void* WorldCellMapBase::GetFirstPos() const
{
    if (m_kItemCount.m_uiCount)
        for (unsigned i = 0; i < m_uiHashSize; ++i)
            if (m_ppkHashTable[i])
                return m_ppkHashTable[i];
    return nullptr;
}
template<> void WorldCellMapBase::GetNext(void*& position, unsigned& key, TESObjectCELL*& cell) const
{
    auto* node = static_cast<WorldCellItem*>(position);
    key = node->m_key;
    cell = node->m_val;
    position = node->m_pkNext;
    if (!position)
        for (unsigned i = KeyToHashIndex(key) + 1; i < m_uiHashSize; ++i)
            if (m_ppkHashTable[i])
            {
                position = m_ppkHashTable[i];
                break;
            }
}
