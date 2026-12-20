#pragma once
#include "NiObject.h"
#include "NiObjectTypeChecks.h"

// @fnv 0x0045baf0
bool NiObject::IsExactKindOf(const NiRTTI* type) const
{
    return GetRTTI() == type;
}
