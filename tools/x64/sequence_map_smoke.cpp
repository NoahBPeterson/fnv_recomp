// Isolated Win32 sequence map. No keyframe files, sequence loading or playback.
#if !defined(_M_IX86) || defined(NDEBUG)
#error The sequence map test requires Win32 with assertions enabled
#endif
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#define FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiStream.h"
#include "fnv_native_binary_stream.inl"
#include "fnv_native_allocator.h"
#include "fnv_native_pointer_pool.inl"
#include "ni_controller_fixture.inl"
#include "archive_nif_test_stream.inl"
#include "NiStringCompare.h"
#include "sequence_compare.inl"

NiFile* NiFile::GetFile(const char*, OpenMode, unsigned) { std::abort(); }

// Only observe the order in which the map releases its last references.
static char released[16];
static unsigned releases;
class NiSequence final : public NiObject
{
public:
    explicit NiSequence(char id) : tag(id) {}
    ~NiSequence() override
    {
        assert(!GetRefCount() && releases < sizeof(released) - 1);
        if (watchedKey)
            assert(*watchedKey == expectedKey);
        released[releases++] = tag;
        released[releases] = 0;
    }
    void LoadBinary(NiStream&) override { std::abort(); }
    char name[3] = "ai";
    const char* const* watchedKey = nullptr;
    const char* expectedKey = nullptr;
private:
    char tag;
};

#include "NiSequenceMap.inl"

namespace {
static_assert(sizeof(SequenceTable) == 0x14 && offsetof(SequenceTable, m_bCopy) == 0x10);
static_assert(sizeof(SequenceMapBase::EntryType) == 12);

void checkEmpty(const SequenceTable& map)
{
    assert(map.m_uiHashSize == 37 && !map.m_kItemCount.m_uiCount);
    assert(FnvMemory::Size(map.m_ppkHashTable) >= 37 * sizeof(void*));
    for (unsigned i = 0; i < map.m_uiHashSize; ++i)
        assert(!map.m_ppkHashTable[i]);
}

void checkReplacement(bool copy)
{
    char first[] = "aaaaaaa", same[] = "aaaaaaa", folded[] = "AaAaaaa";
    SequenceRef old(new NiSequence('x')), replacement(new NiSequence('y'));
    {
        SequenceTable map(37, copy);
        checkEmpty(map);
        assert(map.m_bCopy == copy);
        SequenceMapBase& base = map;
        assert(base.KeyToHashIndex("") == 0 && base.KeyToHashIndex("\x80") == 27);
        assert(base.KeyToHashIndex(first) == 14 && base.KeyToHashIndex(folded) == 14);
        assert(base.IsKeysEqual(first, folded) && !base.IsKeysEqual(first, "aaaaaa"));
        map.SetAt(first, old);
        auto* item = map.m_ppkHashTable[14];
        assert(item && !item->m_pkNext && item->m_val.m_pObject == old.m_pObject);
        const char* key = item->m_key;
        assert((key != first) == copy && !std::strcmp(key, first));
        if (copy) {
            assert(FnvMemory::Size(key) >= sizeof(first));
            first[0] = 'z';
        }
        assert(old->GetRefCount() == 2 && replacement->GetRefCount() == 1);
        map.SetAt(same, replacement);
        assert(map.m_ppkHashTable[14] == item && item->m_key == (copy ? key : same));
        assert(item->m_val.m_pObject == replacement.m_pObject);
        assert(old->GetRefCount() == 1 && replacement->GetRefCount() == 2);
        map.SetAt(folded, item->m_val);
        assert(map.m_kItemCount.m_uiCount == 1 && map.m_ppkHashTable[14] == item);
        assert(item->m_key == (copy ? key : folded) && !std::strcmp(item->m_key, copy ? same : folded));
        assert(replacement->GetRefCount() == 2);
    }
    assert(old->GetRefCount() == 1 && replacement->GetRefCount() == 1);
}

void checkBorrowedRelease()
{
    // A sequence can own the string that names its entry. The replacement
    // key must be installed before the old value's last reference is dropped.
    releases = 0;
    SequenceTable map(37, false);
    auto* old = new NiSequence('o');
    auto* next = new NiSequence('n');
    map.SetAt(old->name, SequenceRef(old));
    auto* entry = map.m_ppkHashTable[13];
    assert(old->GetRefCount() == 1 && entry && entry->m_key == old->name);
    old->watchedKey = &entry->m_key;
    old->expectedKey = next->name;
    map.SetAt(next->name, SequenceRef(next));
    assert(!std::strcmp(released, "o") && next->GetRefCount() == 1);
    assert(map.m_kItemCount.m_uiCount == 1 && entry->m_key == next->name);
    map.RemoveAll();
    assert(!std::strcmp(released, "on"));
}

void checkDrain(bool copy)
{
    releases = 0;
    SequenceTable map(37, copy);
    assert(map.IsKeysEqual("a", "A") && map.KeyToHashIndex("a") == 23 && map.KeyToHashIndex("A") == 28);
    map.SetAt("A", SequenceRef(new NiSequence('A')));
    map.SetAt("a", SequenceRef(new NiSequence('a')));
    auto* last = map.m_ppkHashTable[28];
    assert(last && map.m_ppkHashTable[23] && map.m_kItemCount.m_uiCount == 2);
    map.SetAt("ai", SequenceRef(new NiSequence('1')));
    map.SetAt("bm", SequenceRef(new NiSequence('2')));
    map.SetAt("cq", SequenceRef(new NiSequence('3')));
    auto* head = map.m_ppkHashTable[13];
    assert(head && !std::strcmp(head->m_key, "cq") && map.m_kItemCount.m_uiCount == 5);
    auto* middle = head->m_pkNext;
    assert(middle && !std::strcmp(middle->m_key, "bm"));
    assert(middle->m_pkNext && !std::strcmp(middle->m_pkNext->m_key, "ai") && !middle->m_pkNext->m_pkNext);
    map.SetAt("bm", middle->m_val);
    assert(!releases && middle->m_val->GetRefCount() == 1);
    map.RemoveAll();
    checkEmpty(map);
    assert(!std::strcmp(released, "321aA"));
    map.RemoveAll();
    assert(releases == 5);
    map.SetAt("ai", SequenceRef(new NiSequence('4')));
    assert(map.m_ppkHashTable[13] == last && !last->m_pkNext && last->m_val->GetRefCount() == 1);
}
}

int main()
{
    assert(FnvMemory::Initialize());
    const auto before = NiRefObject::ms_lObjectCount;
    checkBorrowedRelease();
    for (bool copy : {false, true}) {
        checkReplacement(copy);
        checkDrain(copy);
        assert(!std::strcmp(released, "321aA4") && NiRefObject::ms_lObjectCount == before);
    }
    std::puts("Win32 sequence map: ownership, replacement, hash collisions, release order and pool reuse passed");
}
