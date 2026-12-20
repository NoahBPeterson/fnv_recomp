#pragma once
// Raw program and creator maps, emitted only in the program factory unit.
// The PC uses the same bucket and BSCore node policies as the shader map.
#include "NiD3DShaderMapStorage.inl"
#include "NiTMapIteration.inl"
#include "NiD3DProgramErase.inl"
#include <type_traits>

class NiD3DVertexShader;
class NiD3DPixelShader;
class NiD3DShaderProgramCreator;

template<class A, class K, class V>
NiTMapBase<A, K, V>::NiTMapBase(unsigned size)
{
    static_assert(std::is_same_v<A, NiTPointerAllocator<unsigned>> &&
                  std::is_same_v<K, const char*> &&
                  (std::is_same_v<V, NiD3DVertexShader*> || std::is_same_v<V, NiD3DPixelShader*> ||
                   std::is_same_v<V, NiD3DShaderProgramCreator*>), "D3D program map policy");
    AllocateShaderBuckets(*this, size);
}

template<class A, class K, class V>
NiTMapBase<A, K, V>::~NiTMapBase()
{
    RemoveAll();
    _NiFree_00aa10f0(m_ppkHashTable);
}

template<class A, class K, class V>
unsigned NiTMapBase<A, K, V>::KeyToHashIndex(K key) const
{
    return static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(key) % m_uiHashSize);
}

template<class A, class K, class V>
bool NiTMapBase<A, K, V>::IsKeysEqual(K a, K b) const { return a == b; }

template<class A, class K, class V>
void NiTMapBase<A, K, V>::SetValue(EntryType* item, K key, V value)
{
    item->m_key = key;
    item->m_val = value;
}

template<class A, class K, class V>
void NiTMapBase<A, K, V>::ClearValue(EntryType*) {}

template<class A, class K, class V>
bool NiTMapBase<A, K, V>::GetAt(K key, V& value) const
{
    for (auto item = m_ppkHashTable[KeyToHashIndex(key)]; item; item = item->m_pkNext)
    {
        if (IsKeysEqual(key, item->m_key))
        {
            value = item->m_val;
            return true;
        }
    }
    return false;
}

// A642A0 keeps an owned key, but a borrowed key follows its replacement.
template<class A, class K, class V>
void NiTMapBase<A, K, V>::SetAt(K key, V value)
{
    auto& head = m_ppkHashTable[KeyToHashIndex(key)];
    for (auto item = head; item; item = item->m_pkNext)
    {
        if (IsKeysEqual(key, item->m_key))
        {
            if (!static_cast<NiTStringPointerMap<V>*>(this)->m_bCopy)
                item->m_key = key;
            item->m_val = value;
            return;
        }
    }

    auto item = ::new (m_kItemCount.Allocate()) EntryType;
    SetValue(item, key, value);
    item->m_pkNext = head;
    head = item;
    ++m_kItemCount.m_uiCount;
}

template<class A, class K, class V>
void NiTMapBase<A, K, V>::RemoveAll() { DrainShaderBuckets(*this); }

template<class K, class V>
NiTPointerMap<K, V>::NiTPointerMap(unsigned size)
    : NiTMapBase<NiTPointerAllocator<unsigned>, K, V>(size) {}

template<class K, class V>
NiTPointerMap<K, V>::~NiTPointerMap() { this->RemoveAll(); }

template<class K, class V>
NiTMapItem<K, V>* NiTPointerMap<K, V>::NewItem()
{
    return ::new (this->m_kItemCount.Allocate()) NiTMapItem<K, V>;
}

template<class K, class V>
void NiTPointerMap<K, V>::DeleteItem(NiTMapItem<K, V>* item)
{
    item->m_val = nullptr;
    item->~NiTMapItem();
    this->m_kItemCount.Deallocate(item);
}

template<class P, class V>
NiTStringTemplateMap<P, V>::NiTStringTemplateMap(unsigned size, bool copy)
    : P(size), m_bCopy(copy) {}

template<class P, class V>
NiTStringTemplateMap<P, V>::~NiTStringTemplateMap() { FreeOwnedShaderNames(*this); }

template<class P, class V>
unsigned NiTStringTemplateMap<P, V>::KeyToHashIndex(const char* key) const
{
    return ShaderNameBucket(key, this->m_uiHashSize);
}

template<class P, class V>
bool NiTStringTemplateMap<P, V>::IsKeysEqual(const char* a, const char* b) const
{
    return NiStricmp(a, b) == 0;
}

template<class P, class V>
void NiTStringTemplateMap<P, V>::SetValue(NiTMapItem<const char*, V>* item, const char* key, V value)
{
    item->m_key = SaveShaderKey(key, m_bCopy);
    item->m_val = value;
}

template<class P, class V>
void NiTStringTemplateMap<P, V>::ClearValue(NiTMapItem<const char*, V>* item)
{
    if (m_bCopy)
        _NiFree_00aa10f0(const_cast<char*>(item->m_key));
}

template<class V>
NiTStringPointerMap<V>::NiTStringPointerMap(unsigned size, bool copy)
    : NiTStringTemplateMap<NiTPointerMap<const char*, V>, V>(size, copy) {}

template<class V>
NiTStringPointerMap<V>::~NiTStringPointerMap() {}

using ProgramCreatorMap = NiTStringPointerMap<NiD3DShaderProgramCreator*>;
FNV_NI_LAYOUT_CHECK(ProgramCreatorMapSize, sizeof(ProgramCreatorMap), 0x14, 0x28);
FNV_NI_LAYOUT_CHECK(ProgramCreatorEntrySize, sizeof(ProgramCreatorMap::EntryType), 12, 24);

template class NiTStringPointerMap<NiD3DShaderProgramCreator*>;
template class NiTStringPointerMap<NiD3DVertexShader*>;
template class NiTStringPointerMap<NiD3DPixelShader*>;

// Emit just the operations each caller uses, not unrelated Resize/Count methods.
template<class T>
using ProgramMapBase = NiTMapBase<NiTPointerAllocator<unsigned>, const char*, T*>;

template void* ProgramMapBase<NiD3DShaderProgramCreator>::GetFirstPos() const;
template void ProgramMapBase<NiD3DShaderProgramCreator>::GetNext(
    void*&, const char*&, NiD3DShaderProgramCreator*&) const;

template bool ProgramMapBase<NiD3DShaderProgramCreator>::GetAt(const char*, NiD3DShaderProgramCreator*&) const;
template void ProgramMapBase<NiD3DShaderProgramCreator>::SetAt(const char*, NiD3DShaderProgramCreator*);
template bool ProgramMapBase<NiD3DShaderProgramCreator>::RemoveAt(const char*);
template void ProgramMapBase<NiD3DShaderProgramCreator>::RemoveAll();

template bool ProgramMapBase<NiD3DVertexShader>::GetAt(const char*, NiD3DVertexShader*&) const;
template void ProgramMapBase<NiD3DVertexShader>::SetAt(const char*, NiD3DVertexShader*);
template void ProgramMapBase<NiD3DVertexShader>::RemoveAll();

template bool ProgramMapBase<NiD3DPixelShader>::GetAt(const char*, NiD3DPixelShader*&) const;
template void ProgramMapBase<NiD3DPixelShader>::SetAt(const char*, NiD3DPixelShader*);
template void ProgramMapBase<NiD3DPixelShader>::RemoveAll();
