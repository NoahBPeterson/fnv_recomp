#pragma once
#include "NiTStringPointerMap.h"
#include "NiLayoutCheck.h"
#include "NiStringCompare.h"
#include "MemoryManager.h"
#include <cstdint>
#include <cstring>
#include <new>

void* _NiMalloc_00aa1070(unsigned);
void _NiFree_00aa10f0(void*);

namespace {
template<class Map> void AllocateShaderBuckets(Map& map, unsigned size)
{
    map.m_uiHashSize = size;
    map.m_kItemCount.m_uiCount = 0;
    using Item = typename Map::EntryType;
    const auto bytes = size * sizeof(Item*);
    map.m_ppkHashTable = static_cast<Item**>(_NiMalloc_00aa1070(static_cast<unsigned>(bytes)));
    std::memset(map.m_ppkHashTable, 0, bytes);
}

template<class Map> void FreeOwnedShaderNames(Map& map)
{
    // The pointer-map destructor drains the chains after the string-map
    // destructor has run. Its base ClearValue does not free keys again.
    if (map.m_bCopy)
        for (unsigned i = 0; i < map.m_uiHashSize; ++i)
            for (auto item = map.m_ppkHashTable[i]; item; item = item->m_pkNext)
                _NiFree_00aa10f0(const_cast<char*>(item->m_key));
}

unsigned ShaderNameBucket(const char* name, unsigned size)
{
    // A4D6D0 sign-extends each byte. Only the equality test folds case.
    unsigned hash = 0;
    for (; *name; ++name)
        hash = hash * 33u + static_cast<signed char>(*name);
    return hash % size;
}

const char* SaveShaderKey(const char* name, bool copy)
{
    if (!copy)
        return name;
    const auto length = std::strlen(name) + 1;
    auto buffer = static_cast<char*>(_NiMalloc_00aa1070(static_cast<unsigned>(length)));
    strcpy_s(buffer, length, name);
    return buffer;
}
} // namespace

template<class Map> static void DrainShaderBuckets(Map& map)
{
    for (unsigned bucket = 0; bucket < map.m_uiHashSize; ++bucket)
    {
        while (auto item = map.m_ppkHashTable[bucket])
        {
            map.m_ppkHashTable[bucket] = item->m_pkNext;
            map.ClearValue(item);
            map.DeleteItem(item);
        }
    }
    map.m_kItemCount.m_uiCount = 0;
}
