#include "../../../../include/NiShaderLibraryMap.h"
#include <new>

// @fnv 0x00e927f0
// PC E92896 tests the string policy at +10. This specialization is used
// only for NiTStringPointerMap<NiPointer<NiShaderLibrary>>.
template<> void ShaderLibraryMapBase::SetAt(const char* key, ShaderLibraryRef value)
{
    const unsigned bucket = KeyToHashIndex(key);
    for (auto item = m_ppkHashTable[bucket]; item; item = item->m_pkNext)
    {
        if (IsKeysEqual(key, item->m_key))
        {
            if (!static_cast<ShaderLibraryStringTemplateMap*>(this)->m_bCopy)
                item->m_key = key;
            item->m_val = value;
            return;
        }
    }
    auto item = ::new (m_kItemCount.Allocate()) EntryType;
    SetValue(item, key, value);
    item->m_pkNext = m_ppkHashTable[bucket];
    m_ppkHashTable[bucket] = item;
    ++m_kItemCount.m_uiCount;
}
