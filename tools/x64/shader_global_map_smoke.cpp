#include "NiFixedString.h"
#include "NiShaderFactory.h"
#include "fnv_native_allocator.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using Map = NiTFixedStringMap<NiGlobalConstantEntry*>;

static unsigned refs(const NiFixedString& key)
{
    unsigned count;
    std::memcpy(&count, NiGlobalStringTable::GetRealBufferStart(key.m_kHandle), sizeof(count));
    return count;
}

static void check(unsigned buckets)
{
    // Values are opaque to the map. Only the factory owns entry references.
    int markers[3] = {};
    auto a = reinterpret_cast<NiGlobalConstantEntry*>(&markers[0]);
    auto b = reinterpret_cast<NiGlobalConstantEntry*>(&markers[1]);
    auto c = reinterpret_cast<NiGlobalConstantEntry*>(&markers[2]);
    NiFixedString one("one"), same("one"), two("two"), three("three"), blank(""), none;
    assert(one.m_kHandle == same.m_kHandle && blank.m_kHandle != none.m_kHandle);
    const unsigned start = refs(one);
    {
        Map map(buckets);
        auto value = a;
        assert(!map.GetFirstPos() && !map.GetAt(one, value) && value == a);
        assert(!map.RemoveAt(one) && map.m_kItemCount.m_uiCount == 0);
        map.SetAt(one, a);
        map.SetAt(two, b);
        map.SetAt(three, c);
        auto pos = map.GetFirstPos();
        assert(pos && map.m_kItemCount.m_uiCount == 3 && refs(one) == start + 1);
        map.SetAt(same, c);
        assert(map.GetFirstPos() == pos && map.m_kItemCount.m_uiCount == 3);
        assert(map.GetAt(one, value) && value == c && refs(one) == start + 1);
        if (buckets == 1)
        {
            auto head = map.m_ppkHashTable[0];
            assert(head->m_key.m_kHandle == three.m_kHandle);
            assert(head->m_pkNext->m_key.m_kHandle == two.m_kHandle);
            assert(head->m_pkNext->m_pkNext->m_key.m_kHandle == one.m_kHandle);
        }
        assert(map.RemoveAt(two) && !map.RemoveAt(two));
        assert(map.RemoveAt(same) && refs(one) == start);
        assert(map.GetAt(three, value) && value == c);
        assert(map.RemoveAt(three) && !map.GetFirstPos());
        map.SetAt(none, b);
        map.SetAt(blank, nullptr);
        map.SetAt(three, c);
        map.SetAt(one, a);
        assert(map.GetAt(blank, value) && value == nullptr);
        assert(map.GetAt(none, value) && value == b);

        pos = map.GetFirstPos();
        unsigned seen = 0;
        while (pos)
        {
            NiFixedString current(two);
            map.GetNext(pos, current, value);
            const unsigned bit = value == a ? 1 : value == b ? 2 : value == c ? 4 : 8;
            const auto expected = bit == 1 ? &one : bit == 2 ? &none : bit == 4 ? &three : &blank;
            assert(current.m_kHandle == expected->m_kHandle && !(seen & bit));
            assert(map.RemoveAt(current));
            seen |= bit;
        }
        assert(seen == 15 && map.m_kItemCount.m_uiCount == 0 && refs(one) == start);
        map.SetAt(one, a);
        map.SetAt(two, b);
        map.RemoveAll();
        map.RemoveAll();
        assert(refs(one) == start && !map.GetFirstPos() && map.m_kItemCount.m_uiCount == 0);
        map.SetAt(one, b);
        map.SetAt(three, a);
    }
    assert(refs(one) == start && refs(two) == 1 && refs(three) == 1 && refs(blank) == 1);
}

int main()
{
    assert(FnvMemory::Initialize());
    for (int i = 0; i < 3; ++i)
    {
        check(1);
        check(37);
    }
    std::puts("Win32 shader factory map: collisions, replace, key references, release during iteration and cleanup passed");
}
