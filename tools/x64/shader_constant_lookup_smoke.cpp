#include "NiD3DShaderConstantMap.h"
#include "NiStringCompare.h"
#include "NiShaderConstantRelease.h"
#include "NiShaderEntryArray.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include "constant_lookup.inl"

using Map = NiD3DShaderConstantMap;
using Entry = NiShaderConstantMapEntry;

template<class T> struct Record
{
    alignas(T) unsigned char data[sizeof(T)]{};
    T* get() { return reinterpret_cast<T*>(data); }
};

// Test-only callback boundaries: slot 31 forwards to the production lookup;
// slot 1 observes final releases without freeing stack-owned records.
char* NiGlobalStringTable::ms_pcEmptyString = nullptr;
static unsigned finalReleases, globalReleases;
static Entry* dying;
static Entry* globalEntry;

static void __fastcall ObserveDelete(Entry* entry, void*)
{
    assert(entry == dying && entry->m_uiRefCount == 0);
    ++finalReleases;
}

static unsigned __fastcall Lookup(Map* map, void*, const char* key)
{
    return map->Map::LookupSequenceByKey(key);
}

bool __cdecl NiShaderFactory_ReleaseGlobalShaderConstant(const NiFixedString* name)
{
    assert(name != &globalEntry->m_kKey && name->m_kHandle == globalEntry->m_kKey.m_kHandle);
    assert(globalEntry->m_uiRefCount == 1);
    assert(*reinterpret_cast<unsigned*>(name->m_kHandle - 8) == 2);
    ++globalReleases;
    return false; // PC ignores this result and preserves the previous status on success.
}

static void CheckReset()
{
    Record<Map> input;
    Record<Entry> items[6];
    NiShaderEntryPtr storage[8], defined[4], empty;
    Map* map = input.get();
    auto& a = map->m_aspEntries;
    auto& b = map->m_aspDefinedEntries;
    a.m_pBase = storage;
    b.m_pBase = defined;
    a.m_usMaxSize = 8;
    a.m_usGrowBy = 3;
    b.m_usMaxSize = 4;
    map->Map::ResetShaderConstantMap();
    auto put = [&](NiShaderEntryArray& arr, unsigned index, unsigned id, unsigned enabled)
    {
        auto* entry = items[id].get();
        entry->m_bEnabled = enabled;
        ++entry->m_uiRefCount;
        NiShaderEntryPtr ptr;
        ptr.m_pObject = entry;
        arr.SetAt(index, ptr);
    };
    put(a, 0, 0, 0);
    map->Map::ResetShaderConstantMap();
    put(a, 1, 1, 0x100);
    put(a, 2, 2, 1);
    put(a, 3, 3, 0);
    put(a, 4, 4, 0x101);
    put(b, 1, 5, 2); // outer loop tests for exactly 1 in the low byte
    put(b, 2, 2, 1);
    put(b, 3, 2, 1);
    a.SetAt(2, a.m_pBase[2]);
    assert(a.m_usSize == 5 && a.m_usESize == 5 && b.m_usSize == 4 && b.m_usESize == 3);
    map->Map::ResetShaderConstantMap();
    const unsigned order[] = {2, 4, 0, 3, 1};
    for (unsigned i = 0; i < 5; ++i)
        assert(storage[i].m_pObject == items[order[i]].get());
    assert(!defined[0].m_pObject && defined[1].m_pObject == items[2].get());
    assert(defined[2].m_pObject == items[5].get() && defined[3].m_pObject == items[2].get());
    assert(a.m_usMaxSize == 8 && a.m_usGrowBy == 3 && a.m_usSize == 5 && a.m_usESize == 5);
    for (unsigned i = 0; i < 6; ++i)
        assert(items[i].get()->m_uiRefCount == (i == 2 ? 3u : 1u));
    a.SetAt(7, empty);
    assert(a.m_usSize == 8 && a.m_usESize == 5);
    a.SetAt(6, storage[0]);
    assert(a.m_usESize == 6 && items[2].get()->m_uiRefCount == 4);
    a.SetAt(6, empty);
    a.SetAt(6, empty);
    assert(a.m_usESize == 5 && items[2].get()->m_uiRefCount == 3);
    for (auto& item : items)
        ++item.get()->m_uiRefCount; // leave one external owner beyond array destruction
}

static void CheckRemove()
{
    Record<Map> input;
    Record<Entry> item;
    Map* map = input.get();
    void* slots[32]{};
    void* hooks[] = {nullptr, reinterpret_cast<void*>(&ObserveDelete)};
    slots[31] = reinterpret_cast<void*>(&Lookup);
    *reinterpret_cast<void***>(map) = slots;
    struct { unsigned refs, length; char text[8]; } name{1, 3, "Sun"};
    NiShaderEntryPtr storage[1];
    auto& a = map->m_aspEntries;
    a.m_pBase = storage;
    a.m_usMaxSize = a.m_usSize = 1;
    globalEntry = dying = item.get();
    *reinterpret_cast<void***>(dying) = hooks;
    dying->m_kKey.m_kHandle = name.text;
    for (unsigned global = 0; global <= 1; ++global)
    {
        storage[0].m_pObject = dying;
        a.m_usESize = 1;
        dying->m_uiRefCount = 1;
        dying->m_uiFlags = global ? 0x40000012 : 0x20000012;
        map->m_eLastError = 5;
        assert(map->Map::RemoveEntry("SUN") == 5);
        assert(!storage[0].m_pObject && !a.m_usESize && a.m_usSize == 1);
        assert(map->Map::RemoveEntry("Sun") == 0x10 && map->m_eLastError == 0x10);
        assert(globalReleases == global && finalReleases == global + 1 && name.refs == 1);
    }
}

int main()
{
    CheckReset();
    CheckRemove();
    Record<Map> input;
    Record<Entry> entries[5];
    Record<NiPointer<Entry>> normal[5], defined[4];
    Map* map = input.get();
    char names[][16] = {"FogData", "fogdata", "LightData", "FOGDATA", "DefinedOnly"};
    for (unsigned i = 0; i < 5; ++i)
    {
        entries[i].get()->m_kKey.m_kHandle = names[i];
        entries[i].get()->m_uiRefCount = i + 1;
    }

    assert(!map->Map::GetEntry("FogData"));
    assert(map->Map::LookupSequenceByKey("FogData") == ~0u);
    auto& a = map->m_aspEntries;
    a.m_pBase = normal[0].get();
    a.m_usMaxSize = 5;
    a.m_usSize = 4;
    a.m_usESize = 3;
    a.m_pBase[1].m_pObject = entries[0].get();
    a.m_pBase[2].m_pObject = entries[1].get();
    a.m_pBase[3].m_pObject = entries[2].get();
    a.m_pBase[4].m_pObject = entries[4].get(); // outside logical size
    assert(map->Map::GetEntry("fOgDaTa") == entries[0].get());
    assert(!map->Map::GetEntry("DefinedOnly"));
    assert(map->Map::LookupSequenceByKey("lightdata") == 3);
    assert(map->Map::GetEntryAtIndex(2) == entries[1].get());
    assert(!map->Map::GetEntryAtIndex(0));

    auto& d = map->m_aspDefinedEntries;
    d.m_pBase = defined[0].get();
    d.m_usMaxSize = 4;
    d.m_usSize = 3;
    d.m_usESize = 2;
    d.m_pBase[1].m_pObject = entries[3].get();
    d.m_pBase[2].m_pObject = entries[4].get();
    const auto saved = input;
    assert(map->Map::GetEntry("FogData") == entries[3].get());
    assert(map->Map::GetEntry("definedonly") == entries[4].get());
    assert(map->Map::GetEntry("LIGHTDATA") == entries[2].get());
    assert(!map->Map::GetEntry("light"));
    assert(map->Map::LookupSequenceByKey("FOGDATA") == 1);
    assert(map->Map::LookupSequenceByKey("definedonly") == ~0u);
    assert(map->Map::GetEntryAtIndex(1) == entries[0].get());
    assert(std::memcmp(&input, &saved, sizeof input) == 0);
    for (unsigned i = 0; i < 5; ++i)
        assert(entries[i].get()->m_uiRefCount == i + 1);
    puts("PASS Win32 D3D map: name precedence, first match, sparse slots, index, size, misses, borrowed refs, reset, removal.");
}
