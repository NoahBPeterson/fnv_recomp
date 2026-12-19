// Win32 check of the actual ExtraDataList water-zone operations and storage.
// Reference identities are opaque: no actors, Havok world or game assets required.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Win32 with active checks required
#endif
#include <cassert>
#include <cfloat>
#include <cstdio>
#include <cstring>
#include <limits>
#include <mutex>
#include "ExtraDataList.h"
#include "ExtraWaterZoneMap.h"
#include "fnv_native_allocator.h"
#include "water_zone_map_bodies.inl"

static_assert(sizeof(NiTMap<WaterZone*, int>) == 0x10);
static_assert(sizeof(NiTMapItem<WaterZone*, int>) == 12);

static void exerciseWaterMap()
{
    // The stride of 37 zones puts these addresses in one bucket.
    WaterZone zones[75]{};
    auto* high = zones;
    auto* mid = zones + 37;
    auto* low = zones + 74;
    int identity[3]{};
    high->reference = reinterpret_cast<TESObjectREFR*>(identity + 0);
    mid->reference = reinterpret_cast<TESObjectREFR*>(identity + 1);
    low->reference = reinterpret_cast<TESObjectREFR*>(identity + 2);
    high->height = -1.f;
    mid->height = -2.f;
    low->height = -3.f;

    ExtraDataList list;
    list.AddExtra(new BSExtraData(0x0c));
    assert(!list.GetWaterZoneMap() && !list.GetFirstWaterZone() && !list.GetInWaterZone(high));
    assert(!list.SetInWaterZone(high, false));
    assert(!list.GetExtraData(0x7e) && list.GetExtraData(0x0c));

    assert(list.SetInWaterZone(high, true) == high->reference);
    assert(list.GetFirstWaterZone() == high && list.GetInWaterZone(high));
    auto* extra = static_cast<ExtraWaterZoneMap*>(list.GetExtraData(0x7e));
    auto* map = list.GetWaterZoneMap();
    assert(map == &extra->m_map && map->m_uiHashSize == 37);
    auto* buckets = map->m_ppkHashTable;
    assert(FnvMemory::Size(buckets) >= 37 * sizeof(void*));
    const auto index = map->KeyToHashIndex(high);
    assert(map->KeyToHashIndex(mid) == index && map->KeyToHashIndex(low) == index);
    auto* tail = buckets[index];

    // PC 00437850: add always writes 1, and a lower newly added zone wins.
    map->SetAt(high, 3);
    assert(list.SetInWaterZone(high, true) == high->reference);
    int count = 0;
    assert(map->GetAt(high, count) && count == 1);
    assert(buckets[index] == tail && map->m_kItemCount.m_uiCount == 1);
    assert(list.SetInWaterZone(mid, true) == mid->reference);
    auto* middle = buckets[index];
    assert(list.SetInWaterZone(low, true) == low->reference);
    auto* head = buckets[index];
    assert(head->m_pkNext == middle && middle->m_pkNext == tail);
    assert(list.GetFirstWaterZone() == low && extra->pTarget == low);

    map->SetAt(mid, 2);
    assert(list.SetInWaterZone(mid, false) == low->reference);
    assert(map->GetAt(mid, count) && count == 1);
    assert(list.SetInWaterZone(mid, false) == high->reference);
    assert(!FnvMemory::Size(middle) && head->m_pkNext == tail);
    assert(!list.GetInWaterZone(mid) && list.GetInWaterZone(low));
    assert(list.SetInWaterZone(high, false) == low->reference);
    assert(!FnvMemory::Size(tail) && !head->m_pkNext);
    assert(!list.SetInWaterZone(low, false));
    assert(!list.GetWaterZoneMap() && !list.GetExtraData(0x7e));
    assert(!FnvMemory::Size(buckets) && !FnvMemory::Size(head) && !FnvMemory::Size(extra));
    assert(list.GetExtraData(0x0c) && !(list.iFlags[0x7e / 8] & (1u << (0x7e % 8))));

    // On removal the new target is the first strictly highest remaining zone.
    high->height = low->height = 8.f;
    list.SetInWaterZone(high, true);
    list.SetInWaterZone(low, true);
    list.SetInWaterZone(mid, true);
    assert(list.SetInWaterZone(mid, false) == low->reference);
    assert(list.SetInWaterZone(mid, false) == low->reference);
    mid->height = -FLT_MAX;
    assert(list.SetInWaterZone(mid, true) == low->reference);
    mid->height = std::numeric_limits<float>::quiet_NaN();
    assert(list.SetInWaterZone(mid, true) == low->reference);
    map = list.GetWaterZoneMap();
    map->SetAt(mid, -1);
    assert(!list.GetInWaterZone(mid));
    buckets = map->m_ppkHashTable;
    head = buckets[index];
    list.BaseExtraList_RemoveAll(true);
    assert(!FnvMemory::Size(buckets) && !FnvMemory::Size(head));
    assert(!list.pHead);
}

int main()
{
    assert(FnvMemory::Initialize());
    for (int cycle = 0; cycle < 3; ++cycle)
        exerciseWaterMap();
    std::puts("Win32 water zones: typed list, collisions, signed counts, target selection and teardown passed");
}
