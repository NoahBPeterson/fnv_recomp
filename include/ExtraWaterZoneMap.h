#pragma once

#include "BSExtraData.h"
#include "NiTMap.h"
#include "WaterZone.h"

// pdb: class ExtraWaterZoneMap, size 0x20, bases: BSExtraData, 2 members
class ExtraWaterZoneMap : public BSExtraData
{
public:
    ExtraWaterZoneMap();
    ~ExtraWaterZoneMap() override;
    void SetInWaterZone(WaterZone* zone, bool add);

    // 0x004383b0 installs vftable 0x01015fbc: NiTMap<WaterZone*, int>.
    NiTMap<WaterZone*, int> m_map;
    WaterZone* pTarget;
};

FNV_NI_LAYOUT_CHECK(ExtraWaterZoneMapOffset, offsetof(ExtraWaterZoneMap, m_map), 0xc, 0x18);
FNV_NI_LAYOUT_CHECK(ExtraWaterZoneTargetOffset, offsetof(ExtraWaterZoneMap, pTarget), 0x1c, 0x38);
FNV_NI_LAYOUT_CHECK(ExtraWaterZoneMapSize, sizeof(ExtraWaterZoneMap), 0x20, 0x40);
