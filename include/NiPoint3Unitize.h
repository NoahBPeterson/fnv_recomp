#pragma once
#include "NiPoint3.h"

namespace FnvMath
{
    // Some callers store three floats in a different owning type. Do not
    // reinterpret the enclosing object (or its vtable) as a NiPoint3.
    inline void UnitizeComponents(float& x, float& y, float& z)
    {
        NiPoint3 point;
        point.x = x;
        point.y = y;
        point.z = z;
        point.Unitize_004a0c10();
        x = point.x;
        y = point.y;
        z = point.z;
    }
}
