// 0061fba0, 0062e590, 0062e500. The reference and the collidable
// are addresses. They are not FormIDs, including inside the target array.
#include "BSSimpleArray.h"
#include "fnv_native_allocator.h"

struct WaterContactTarget
{
    void* dispatch;
    unsigned char padding[16 - sizeof(void*)];
    unsigned flags;
    WaterContactTarget* next;
    void* collidable;
    TESObjectREFR* reference;
    // The aligned vectors occupy a whole lane each. Aligning a
    // 12-byte member alone lets MSVC put state in the last lane.
    struct alignas(16) Vector { NiPoint3 xyz; };
    Vector position, direction;
    unsigned state;
    alignas(16) BSSimpleArray<void*> contacts;
};
static_assert(offsetof(WaterContactTarget, state) == (sizeof(void*) == 4 ? 0x40 : 0x50));
static_assert(offsetof(WaterContactTarget, contacts) == (sizeof(void*) == 4 ? 0x50 : 0x60));
static_assert(sizeof(WaterContactTarget) == (sizeof(void*) == 4 ? 96 : 128));

#include "WaterZone.h"

struct WaterRecord
{
    TESObjectREFR* reference;
    Body_62e970* body;
    TESObjectREFR* water;
    WaterZone* zone;
    void* source;
};
static_assert(sizeof(WaterRecord) == 5 * sizeof(void*));

TESWaterListener::~TESWaterListener()
{
    FnvCellPhysics::DrainWaterRemovals(pending, [this](WaterRecord* record) {
        RemoveReferenceFromZone(record);
    });
    delete[] levels;
}
