#pragma once

#include <stddef.h>
#include "NiLayoutCheck.h"

class TESObjectREFR;
class WaterSurface;
struct WaterContactTarget;

// ZoneEntry holds a four-word bhkTTNode followed by its target list.
class WaterZone
{
public:
    void* dispatch;
    unsigned flags;
    WaterZone* next;
    void* collidable;
    TESObjectREFR* reference;
    WaterContactTarget* targets;
    float height;
    WaterSurface* pGroup;
};
FNV_NI_LAYOUT_CHECK(WaterZoneSize, sizeof(WaterZone), 0x20, 0x40);
FNV_NI_LAYOUT_CHECK(WaterZoneReferenceOffset, offsetof(WaterZone, reference), 0x10, 0x20);
FNV_NI_LAYOUT_CHECK(WaterZoneHeightOffset, offsetof(WaterZone, height), 0x18, 0x30);
