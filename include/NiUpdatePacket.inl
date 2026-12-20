#pragma once
#include "NiUpdateData.h"

// @fnv 0x0043d410
// PC stores time, then two byte flags at +4/+5 and clears +6 through +8.
NiUpdateData::NiUpdateData(float time, bool updateControllers, bool isMultiThreaded)
    : fTime(time), pad1(updateControllers), pad2(isMultiThreaded), pad3(false), pad4(false), pad5(false)
{}
