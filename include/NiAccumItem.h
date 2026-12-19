#pragma once

#include "NiLayoutCheck.h"
#include "NiMatrix3.h"
#include "NiQuatTransform.h"

// Per-slot state at 0x00a362f0. The time is transient, not part of the stream.
class AccumItem
{
public:
    AccumItem() noexcept;
    void ResetRotation();

    float time;
    NiQuatTransform value, accum;
    NiMatrix3 rotation;
};

FNV_NI_LAYOUT_CHECK(AccumItemSize, sizeof(AccumItem), 0x68, 0x68);
FNV_NI_LAYOUT_CHECK(AccumItemValue, offsetof(AccumItem, value), 0x04, 0x04);
FNV_NI_LAYOUT_CHECK(AccumItemAccum, offsetof(AccumItem, accum), 0x24, 0x24);
FNV_NI_LAYOUT_CHECK(AccumItemRotation, offsetof(AccumItem, rotation), 0x44, 0x44);
