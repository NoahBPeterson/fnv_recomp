// NiShaderFactory's member at +08. These specializations own map nodes
// and interned keys, never a reference on the constant entry itself.
#include "NiFixedString.h"
#include "NiShaderFactory.h"
#include "NiLayoutCheck.h"
#include "MemoryManager.h"
#include <cstdint>
#include <cstring>
#include <new>

using GlobalMap = NiTFixedStringMap<NiGlobalConstantEntry*>;
using GlobalNode = NiTMapItem<NiFixedString, NiGlobalConstantEntry*>;
using GlobalMapBase = NiTFixedStringMapBase<DFALL<GlobalNode>, NiGlobalConstantEntry*>;

FNV_NI_LAYOUT_CHECK(GlobalMapSize, sizeof(GlobalMap), 0x10, 0x20);
FNV_NI_LAYOUT_CHECK(GlobalNodeSize, sizeof(GlobalNode), 0x0c, 0x18);

void* _NiMalloc_00aa1070(unsigned);
void _NiFree_00aa10f0(void*);

template<> GlobalMapBase::NiTFixedStringMapBase(unsigned int size)
{
    m_uiHashSize = size;
    m_kItemCount.m_uiCount = 0;
    const auto bytes = size * sizeof(GlobalNode*);
    m_ppkHashTable = static_cast<GlobalNode**>(_NiMalloc_00aa1070(static_cast<unsigned>(bytes)));
    std::memset(m_ppkHashTable, 0, bytes);
}

template<> GlobalMap::NiTFixedStringMap(unsigned int size) : GlobalMapBase(size) {}

// @fnv 0x00a6ef50
template<> GlobalNode* GlobalMap::NewItem()
{
    void* storage = MemoryManager::GetSingleton().Allocate(sizeof(GlobalNode));
    return ::new (storage) GlobalNode;
}

// @fnv 0x00aa0330
template<> void GlobalMap::DeleteItem(GlobalNode* item)
{
    if (item->m_key.m_kHandle)
    {
        auto old = item->m_key.m_kHandle;
        item->m_key.m_kHandle = NiGlobalStringTable::AddString(nullptr);
        NiGlobalStringTable::DecRefCount(old);
    }
    item->m_val = nullptr;
    item->~GlobalNode();
    MemoryManager::GetSingleton().Deallocate(item);
}

template<> unsigned int GlobalMapBase::KeyToHashIndex(const NiFixedString& key) const
{
    return static_cast<unsigned int>(reinterpret_cast<std::uintptr_t>(key.m_kHandle) % m_uiHashSize);
}

static void CopyConstantKey(NiFixedString& to, const NiFixedString& from)
{
    auto handle = from.m_kHandle;
    if (to.m_kHandle == handle)
        return;
    NiGlobalStringTable::IncRefCount(handle);
    NiGlobalStringTable::DecRefCount(to.m_kHandle);
    to.m_kHandle = handle;
}

// @fnv 0x00a6e550
template<> void GlobalMapBase::SetValue(GlobalNode* item, const NiFixedString& key, NiGlobalConstantEntry* value)
{
    CopyConstantKey(item->m_key, key);
    item->m_val = value;
}


// PC A6E980: a hit changes the value in place, a miss prepends to the chain.
template<> void GlobalMapBase::SetAt(const NiFixedString& key, NiGlobalConstantEntry* value)
{
    const unsigned bucket = KeyToHashIndex(key);
    for (auto item = m_ppkHashTable[bucket]; item; item = item->m_pkNext)
    {
        if (item->m_key.m_kHandle == key.m_kHandle)
        {
            SetValue(item, key, value);
            return;
        }
    }
    auto item = NewItem();
    SetValue(item, key, value);
    item->m_pkNext = m_ppkHashTable[bucket];
    m_ppkHashTable[bucket] = item;
    ++m_kItemCount.m_uiCount;
}

template<> bool GlobalMapBase::GetAt(const NiFixedString& key, NiGlobalConstantEntry*& value) const
{
    for (auto item = m_ppkHashTable[KeyToHashIndex(key)]; item; item = item->m_pkNext)
    {
        if (item->m_key.m_kHandle == key.m_kHandle)
        {
            value = item->m_val;
            return true;
        }
    }
    return false;
}

// @fnv 0x00aa0250
template<> bool GlobalMapBase::RemoveAt(const NiFixedString& key)
{
    auto link = &m_ppkHashTable[KeyToHashIndex(key)];
    while (auto item = *link)
    {
        if (item->m_key.m_kHandle == key.m_kHandle)
        {
            *link = item->m_pkNext;
            DeleteItem(item);
            --m_kItemCount.m_uiCount;
            return true;
        }
        link = &item->m_pkNext;
    }
    return false;
}

template<> void* GlobalMapBase::GetFirstPos() const
{
    for (unsigned i = 0; i < m_uiHashSize; ++i)
        if (m_ppkHashTable[i])
            return m_ppkHashTable[i];
    return nullptr;
}

// PC A8F770: advance before the caller can release the current constant.
template<> void GlobalMapBase::GetNext(void*& pos, NiFixedString& key, NiGlobalConstantEntry*& value) const
{
    auto item = static_cast<GlobalNode*>(pos);
    CopyConstantKey(key, item->m_key);
    value = item->m_val;
    pos = item->m_pkNext;
    if (!pos)
        for (unsigned i = KeyToHashIndex(item->m_key) + 1; i < m_uiHashSize && !pos; ++i)
            pos = m_ppkHashTable[i];
}

// PC AA01F0. Both destructor stages clear the chains.
template<> void GlobalMapBase::RemoveAll()
{
    for (unsigned i = 0; i < m_uiHashSize; ++i)
    {
        while (auto item = m_ppkHashTable[i])
        {
            m_ppkHashTable[i] = item->m_pkNext;
            DeleteItem(item);
        }
    }
    m_kItemCount.m_uiCount = 0;
}

// @fnv 0x00aa02b0
template<> GlobalMapBase::~NiTFixedStringMapBase()
{
    RemoveAll();
    _NiFree_00aa10f0(m_ppkHashTable);
}

// @fnv 0x00aa02f0
template<> GlobalMap::~NiTFixedStringMap()
{
    RemoveAll();
}
