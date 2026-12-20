
// The only routine attributed to this optimization variant is the
// TallGrassShaderProperty geometry cache. Preserve its link-unit ownership.
#include "../../bsshader/tallgrassshaderproperty_decls.h"
#include <cstring>

template<>
GrassGeometryMap::NiTStringTemplateMap(unsigned size, bool copy)
    : NiTPointerMap<const char*, GrassGeometry>(size), m_bCopy(copy) {}

// 0xb60420 releases only owned keys here. The pointer map destructor then
// drops each smart pointer and returns each node to the shared pool.
template<>
GrassGeometryMap::~NiTStringTemplateMap()
{
    if (m_bCopy)
        for (unsigned i = 0; i < m_uiHashSize; ++i)
            for (auto* node = m_ppkHashTable[i]; node; node = node->m_pkNext)
                _NiFree_00aa10f0(const_cast<char*>(node->m_key));
}

// PC 0xa4d6d0 hashes raw signed bytes, despite the case-insensitive
// comparison at 0xb7fce0. Only keys in the same bucket are compared.
template<>
unsigned GrassGeometryMap::KeyToHashIndex(const char* name) const
{
    unsigned hash = 0;
    while (*name)
        hash = hash * 33 + static_cast<signed char>(*name++);
    return hash % m_uiHashSize;
}

template<>
bool GrassGeometryMap::IsKeysEqual(const char* a, const char* b) const
{
    return _stricmp(a, b) == 0;
}

// 0xb604b0 and 0xe935b0.
template<>
void GrassGeometryMap::SetValue(EntryType* slot, const char* key, GrassGeometry value)
{
    if (m_bCopy)
    {
        const size_t length = std::strlen(key);
        if (length >= UINT_MAX)
            throw std::bad_alloc();
        auto* copy = static_cast<char*>(_NiMalloc_00aa1070(static_cast<unsigned>(length + 1)));
        if (!copy)
            throw std::bad_alloc();
        std::memcpy(copy, key, length + 1);
        key = copy;
    }
    slot->m_key = key;
    slot->m_val = value;
}

template<>
void GrassGeometryMap::ClearValue(EntryType* slot)
{
    if (m_bCopy)
        _NiFree_00aa10f0(const_cast<char*>(slot->m_key));
}

// @fnv 0x00b61890
GrassGeometryBase* TallGrassShaderProperty::GetGeometryCacheMap()
{
    static GrassGeometryMap cache(37, true);
    return &cache;
}
