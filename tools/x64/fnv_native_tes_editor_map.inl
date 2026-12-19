// The editor-ID map at 0x011c54c8 stores owned key strings and
// non-owning form pointers. Keep the original case-insensitive predicate.
#include <cctype>
#include <new>

using EditorItem = NiTMapItem<const char*, TESForm*>;
using EditorMapBase = NiTMapBase<DFALL<EditorItem>, const char*, TESForm*>;
using EditorMap = NiTMap<const char*, TESForm*>;
using EditorStrings = NiTStringTemplateMap<EditorMap, TESForm*>;

template<>
EditorMapBase::NiTMapBase(unsigned buckets)
    : m_uiHashSize(buckets), m_ppkHashTable(nullptr), m_kItemCount{}
{
    const size_t bytes = size_t(buckets) * sizeof *m_ppkHashTable;
    if (!bytes)
        return;
    m_ppkHashTable = static_cast<EditorItem**>(FnvMemory::Allocate(bytes, alignof(EditorItem*)));
    if (!m_ppkHashTable)
        throw std::bad_alloc();
    memset(m_ppkHashTable, 0, bytes);
}

template<> EditorMapBase::~NiTMapBase() { FnvMemory::Free(m_ppkHashTable); }

template<> unsigned EditorMapBase::KeyToHashIndex(const char* key) const
{
    return reinterpret_cast<uintptr_t>(key) % m_uiHashSize;
}
template<> bool EditorMapBase::IsKeysEqual(const char* a, const char* b) const { return a == b; }
template<> void EditorMapBase::SetValue(EditorItem* item, const char* key, TESForm* value)
{
    item->m_key = key;
    item->m_val = value;
}
template<> void EditorMapBase::ClearValue(EditorItem*) {}

template<> EditorMap::NiTMap(unsigned buckets) : EditorMapBase(buckets) {}
template<> EditorMap::~NiTMap() { RemoveAll(); }
template<> EditorItem* EditorMap::NewItem()
{
    auto* memory = FnvMemory::Allocate(sizeof(EditorItem), alignof(EditorItem));
    if (!memory)
        throw std::bad_alloc();
    return ::new (memory) EditorItem{};
}
template<> void EditorMap::DeleteItem(EditorItem* item)
{
    item->~EditorItem();
    FnvMemory::Free(item);
}

template<> EditorStrings::NiTStringTemplateMap(unsigned buckets, bool copy) : EditorMap(buckets), m_bCopy(copy) {}
template<> EditorStrings::~NiTStringTemplateMap() { RemoveAll(); }
template<> NiTStringMap<TESForm*>::NiTStringMap(unsigned buckets, bool copy) : EditorStrings(buckets, copy) {}

namespace {
unsigned EditorIdHash(const char* key, bool foldCase, unsigned buckets)
{
    unsigned hash = 0;
    for (auto* ch = reinterpret_cast<const unsigned char*>(key); *ch; ++ch)
    {
        const int byte = foldCase ? std::tolower(*ch) : *ch;
        hash = 33 * hash + static_cast<signed char>(byte);
    }
    return hash % buckets;
}
}

template<> unsigned EditorStrings::KeyToHashIndex(const char* key) const
{
    return EditorIdHash(key, false, m_uiHashSize);
}
template<> bool EditorStrings::IsKeysEqual(const char* a, const char* b) const { return strcmp(a, b) == 0; }
template<> void EditorStrings::SetValue(EditorItem* item, const char* key, TESForm* value)
{
    if (m_bCopy)
    {
        const size_t bytes = strlen(key) + 1;
        auto* copy = static_cast<char*>(FnvMemory::Allocate(bytes));
        if (!copy)
            throw std::bad_alloc();
        memcpy(copy, key, bytes);
        key = copy;
    }
    item->m_key = key;
    item->m_val = value;
}
template<> void EditorStrings::ClearValue(EditorItem* item)
{
    if (m_bCopy)
        FnvMemory::Free(const_cast<char*>(item->m_key));
}
template<> unsigned BSTCaseInsensitiveStringMap<TESForm*>::KeyToHashIndex(const char* key) const
{
    return EditorIdHash(key, true, m_uiHashSize);
}
template<> bool BSTCaseInsensitiveStringMap<TESForm*>::IsKeysEqual(const char* a, const char* b) const
{
    return _stricmp(a, b) == 0;
}

template<> void EditorMapBase::RemoveAll()
{
    if (!m_kItemCount.m_uiCount)
        return;
    for (unsigned i = 0; i < m_uiHashSize; ++i)
    {
        auto*& head = m_ppkHashTable[i];
        while (head)
        {
            auto* item = head;
            head = head->m_pkNext;
            ClearValue(item);
            DeleteItem(item);
        }
    }
    m_kItemCount.m_uiCount = 0;
}

template<> bool EditorMapBase::GetAt(const char* key, TESForm*& value) const
{
    if (!key || !m_uiHashSize)
        return false;
    for (auto* item = m_ppkHashTable[KeyToHashIndex(key)]; item; item = item->m_pkNext)
        if (IsKeysEqual(item->m_key, key))
        {
            value = item->m_val;
            return true;
        }
    return false;
}

template<> void EditorMapBase::SetAt(const char* key, TESForm* value)
{
    if (!key || !m_uiHashSize)
        return;
    auto*& head = m_ppkHashTable[KeyToHashIndex(key)];
    for (auto* item = head; item; item = item->m_pkNext)
        if (IsKeysEqual(item->m_key, key))
        {
            item->m_val = value;
            return;
        }
    auto* item = NewItem();
    try
    {
        SetValue(item, key, value);
    }
    catch (...)
    {
        DeleteItem(item);
        throw;
    }
    item->m_pkNext = head;
    head = item;
    ++m_kItemCount.m_uiCount;
}

void TESForm::RegisterEditorID(const char* editorID, TESForm* form)
{
    if (editorID && *editorID && ms_pEditorIDMap)
        ms_pEditorIDMap->SetAt(editorID, form);
}
