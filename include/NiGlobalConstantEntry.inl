#include "NiGlobalConstantEntry.h"
#include "NiShaderConstantRelease.h"
#include "NiShaderFactory.h"
#include "NiLayoutCheck.h"
#include <cstring>
#include <new>

FNV_NI_LAYOUT_CHECK(ConstantEntrySize, sizeof(NiGlobalConstantEntry), 0x18, 0x28);
FNV_NI_LAYOUT_CHECK(ConstantEntryKey, offsetof(NiGlobalConstantEntry, m_kKey), 0x08, 0x10);
FNV_NI_LAYOUT_CHECK(ConstantEntryType, offsetof(NiGlobalConstantEntry, m_eType), 0x0c, 0x18);
FNV_NI_LAYOUT_CHECK(ConstantEntryCapacity, offsetof(NiGlobalConstantEntry, m_uiDataSize), 0x10, 0x1c);
FNV_NI_LAYOUT_CHECK(ConstantEntryBytes, offsetof(NiGlobalConstantEntry, m_pvDataSource), 0x14, 0x20);

void* _NiMalloc_00aa1070(unsigned);
void _NiFree_00aa10f0(void*);

// @fnv 0x00aa00d0
// PC AA010C allocates a separate key wrapper. AA0138 copies its handle
// into the entry with another reference; AA0190 releases only that copy.
// Preserve the retail wrapper lifetime here, including its retained reference.
NiGlobalConstantEntry::NiGlobalConstantEntry(const char* key, unsigned type, unsigned size, const void* data)
    : m_kKey(*new NiFixedString(key)), m_eType(type), m_uiDataSize(0), m_pvDataSource(nullptr)
{
    ResizeAndCopy(size, data);
}

// @fnv 0x00aa1010
void NiGlobalConstantEntry::ResizeAndCopy(unsigned size, const void* data)
{
    if (size > m_uiDataSize)
    {
        _NiFree_00aa10f0(m_pvDataSource);
        m_pvDataSource = nullptr;
        m_uiDataSize = size;
    }
    if (!m_pvDataSource)
        m_pvDataSource = _NiMalloc_00aa1070(m_uiDataSize);
    if (data)
        std::memmove(m_pvDataSource, data, size);
}

// @fnv 0x00aa0190
NiGlobalConstantEntry::~NiGlobalConstantEntry()
{
    _NiFree_00aa10f0(m_pvDataSource);
}

// @fnv 0x00aa0400
// src: XBOX_RETAIL_PDB 0x00aa0400
// pdb: NiShaderFactory::RegisterGlobalShaderConstant | NiShaderFactory.obj | retail, call graph, high
// pdb params: kKey, eType, uiDataSize, pvInitialData
// pdb locals: pkEntry, kGlobalKey
bool __cdecl NiShaderFactory_RegisterGlobalShaderConstant(const NiFixedString& key, unsigned int type,
                                                         unsigned int size, const void* data)
{
    auto factory = NiShaderFactory::GetInstance();
    if (!factory)
        return false;
    NiGlobalConstantEntry* entry = nullptr;
    if (factory->m_kGlobalConstantMap.GetAt(key, entry) && entry)
    {
        if (entry->m_eType != type)
            return false;
        entry->IncRefCount();
        return true;
    }

    void* memory = NiMemObject::operator new(sizeof(NiGlobalConstantEntry));
    if (!memory)
        return false;
    entry = ::new (memory) NiGlobalConstantEntry(key.m_kHandle, type, size, data);
    entry->IncRefCount();
    NiFixedString copy(key);
    NiShaderFactory::GetInstance()->m_kGlobalConstantMap.SetAt(copy, entry);
    return true;
}

// Finds the global constant entry for pkName in the shader factory, decrements its ref count, and deletes it when it reaches zero.
// @fnv 0x00aa04e0
// src: XBOX_RETAIL_PDB 0x00aa04e0
// pdb: NiShaderFactory::ReleaseGlobalShaderConstant | NiShaderFactory.obj | retail, call graph, high
// pdb params: kKey
// pdb locals: pkEntry, kRemoveKey
bool __cdecl NiShaderFactory_ReleaseGlobalShaderConstant(const NiFixedString* kKey)
{
    auto factory = NiShaderFactory::GetInstance();
    if (!factory)
        return false;
    NiGlobalConstantEntry* entry = nullptr;
    if (!factory->m_kGlobalConstantMap.GetAt(*kKey, entry) || !entry)
        return false;

    // Unlink the last reference before DeleteThis can destroy the key.
    NiFixedString copy(*kKey);
    factory = NiShaderFactory::GetInstance();
    if (entry->m_uiRefCount == 1)
        factory->m_kGlobalConstantMap.RemoveAt(copy);
    entry->DecRefCount();
    return true;
}
