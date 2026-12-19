
#include "../../include/NiTPointerMap.h"
#include "../../include/BGSDistantTreeBlock.h"

#include "bsmap.inl"
#include "bs_uint_pointer_map.h"

// PC 0x00a1e380: same algorithm as the heap map, but values are not heaps.
bool BSUIntPointerMap::GetAt(unsigned int key, void*& value) const
{
    if (!bucketCount)
        return false;
    for (Entry* item = buckets[KeyToHashIndex(key)]; item; item = item->m_pkNext)
    {
        if (IsKeysEqual(key, item->m_key))
        {
            value = item->m_val;
            return true;
        }
    }
    return false;
}

BSUIntPointerMap::Entry* BSUIntPointerMap::GetFirstPos() const
{
    for (unsigned int i = 0; i < bucketCount; ++i)
        if (buckets[i])
            return buckets[i];
    return nullptr;
}

// PC 0x00a0c850: exhaust this chain before scanning later buckets.
void BSUIntPointerMap::GetNext(Entry*& pos, unsigned int& key, void*& value) const
{
    key = pos->m_key;
    value = pos->m_val;
    pos = pos->m_pkNext;
    if (pos)
        return;
    for (unsigned int i = KeyToHashIndex(key) + 1; i < bucketCount; ++i)
        if (buckets[i])
        {
            pos = buckets[i];
            return;
        }
}
