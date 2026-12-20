// The D3D factory uses two specializations. The shader map owns names,
// the library map borrows names from its reference-counted values.
#include "NiShaderLibraryMap.h"
#include "NiD3DShaderMapStorage.inl"

using ShaderMapBase = NiTMapBase<NiTPointerAllocator<unsigned>, const char*, NiShader*>;
using ShaderPointerMap = NiTPointerMap<const char*, NiShader*>;
using ShaderStringTemplateMap = NiTStringTemplateMap<ShaderPointerMap, NiShader*>;
using ShaderStringMap = NiTStringPointerMap<NiShader*>;

FNV_NI_LAYOUT_CHECK(ShaderStringMapSize, sizeof(ShaderStringMap), 0x14, 0x28);
FNV_NI_LAYOUT_CHECK(LibraryStringMapSize, sizeof(ShaderLibraryStringMap), 0x14, 0x28);
FNV_NI_LAYOUT_CHECK(ShaderMapEntrySize, sizeof(ShaderMapBase::EntryType), 12, 24);
FNV_NI_LAYOUT_CHECK(LibraryMapEntrySize, sizeof(ShaderLibraryMapBase::EntryType), 12, 24);

template<> void ShaderMapBase::RemoveAll() { DrainShaderBuckets(*this); }
template<> void ShaderLibraryMapBase::RemoveAll() { DrainShaderBuckets(*this); }

template<> ShaderMapBase::NiTMapBase(unsigned size) { AllocateShaderBuckets(*this, size); }
template<> ShaderMapBase::~NiTMapBase()
{
    RemoveAll();
    _NiFree_00aa10f0(m_ppkHashTable);
}

template<> unsigned ShaderMapBase::KeyToHashIndex(const char* key) const
{
    return static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(key) % m_uiHashSize);
}

// @fnv 0x00e92590
template<> bool ShaderMapBase::IsKeysEqual(const char* left, const char* right) const
{
    return left == right;
}

template<> void ShaderMapBase::SetValue(EntryType* item, const char* key, NiShader* value)
{
    item->m_key = key;
    item->m_val = value;
}

template<> void ShaderMapBase::ClearValue(EntryType*) {}

template<> ShaderPointerMap::NiTPointerMap(unsigned size) : ShaderMapBase(size) {}
template<> ShaderPointerMap::~NiTPointerMap() { RemoveAll(); }

template<> ShaderMapBase::EntryType* ShaderPointerMap::NewItem()
{
    return ::new (m_kItemCount.Allocate()) EntryType;
}

template<> void ShaderPointerMap::DeleteItem(EntryType* item)
{
    item->m_val = nullptr;
    item->~EntryType();
    m_kItemCount.Deallocate(item);
}

template<> ShaderStringTemplateMap::NiTStringTemplateMap(unsigned size, bool copy)
    : ShaderPointerMap(size), m_bCopy(copy) {}

// @fnv 0x00e92520
template<> ShaderStringTemplateMap::~NiTStringTemplateMap() { FreeOwnedShaderNames(*this); }

template<> unsigned ShaderStringTemplateMap::KeyToHashIndex(const char* key) const
{
    return ShaderNameBucket(key, m_uiHashSize);
}

template<> bool ShaderStringTemplateMap::IsKeysEqual(const char* left, const char* right) const
{
    return NiStricmp(left, right) == 0;
}

template<> void ShaderStringTemplateMap::SetValue(EntryType* item, const char* key, NiShader* value)
{
    item->m_key = SaveShaderKey(key, m_bCopy);
    item->m_val = value;
}

template<> void ShaderStringTemplateMap::ClearValue(EntryType* item)
{
    if (m_bCopy)
        _NiFree_00aa10f0(const_cast<char*>(item->m_key));
}

template<> ShaderStringMap::NiTStringPointerMap(unsigned size, bool copy)
    : ShaderStringTemplateMap(size, copy) {}
template<> ShaderStringMap::~NiTStringPointerMap() {}

template<> ShaderLibraryMapBase::NiTMapBase(unsigned size) { AllocateShaderBuckets(*this, size); }
template<> ShaderLibraryMapBase::~NiTMapBase()
{
    RemoveAll();
    _NiFree_00aa10f0(m_ppkHashTable);
}

template<> unsigned ShaderLibraryMapBase::KeyToHashIndex(const char* key) const
{
    return static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(key) % m_uiHashSize);
}

template<> bool ShaderLibraryMapBase::IsKeysEqual(const char* left, const char* right) const
{
    return left == right;
}

template<> void ShaderLibraryMapBase::SetValue(EntryType* item, const char* key, ShaderLibraryRef value)
{
    item->m_key = key;
    item->m_val = value;
}

template<> void ShaderLibraryMapBase::ClearValue(EntryType*) {}

template<> ShaderLibraryPointerMap::NiTPointerMap(unsigned size) : ShaderLibraryMapBase(size) {}
template<> ShaderLibraryPointerMap::~NiTPointerMap() { RemoveAll(); }

template<> ShaderLibraryMapBase::EntryType* ShaderLibraryPointerMap::NewItem()
{
    return ::new (m_kItemCount.Allocate()) EntryType;
}

template<> void ShaderLibraryPointerMap::DeleteItem(EntryType* item)
{
    item->m_val = ShaderLibraryRef();
    item->~EntryType();
    m_kItemCount.Deallocate(item);
}

template<> ShaderLibraryStringTemplateMap::NiTStringTemplateMap(unsigned size, bool copy)
    : ShaderLibraryPointerMap(size), m_bCopy(copy) {}

// @fnv 0x00e925a0
template<> ShaderLibraryStringTemplateMap::~NiTStringTemplateMap() { FreeOwnedShaderNames(*this); }

template<> unsigned ShaderLibraryStringTemplateMap::KeyToHashIndex(const char* key) const
{
    return ShaderNameBucket(key, m_uiHashSize);
}

template<> bool ShaderLibraryStringTemplateMap::IsKeysEqual(const char* left, const char* right) const
{
    return NiStricmp(left, right) == 0;
}

// @fnv 0x00e92910
template<> void ShaderLibraryStringTemplateMap::SetValue(EntryType* item, const char* key, ShaderLibraryRef value)
{
    item->m_key = SaveShaderKey(key, m_bCopy);
    item->m_val = value;
}

template<> void ShaderLibraryStringTemplateMap::ClearValue(EntryType* item)
{
    if (m_bCopy)
        _NiFree_00aa10f0(const_cast<char*>(item->m_key));
}

template<> ShaderLibraryStringMap::NiTStringPointerMap(unsigned size, bool copy)
    : ShaderLibraryStringTemplateMap(size, copy) {}
template<> ShaderLibraryStringMap::~NiTStringPointerMap() {}
