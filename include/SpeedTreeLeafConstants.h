#pragma once

#include "NiPoint4.h"

namespace SpeedTreeLeafConstants
{
    // 01200618..01200677: one PC vertex constant binding (c11..c16).
    // The intervening RTTI at 01200610 separates the accumulators from it.
    struct Group
    {
        NiPoint4 direction;
        NiPoint4 light;
        NiPoint4 billboardRight;
        NiPoint4 billboardUp;
        NiPoint4 first;
        NiPoint4 second;

        // The CRT zeroes the whole block once. A new leaf shader leaves
        // the current direction and light alone (00BB2A00).
        void ResetLeafRows()
        {
            billboardRight = {1, 1, 1, 1};
            billboardUp = {1, 1, 1, 1};
            first = {};
            second = {};
        }
    };
    static_assert(sizeof(Group) == 0x60, "PC grouped vertex constants");
    static_assert(offsetof(Group, billboardRight) == 0x20 && offsetof(Group, billboardUp) == 0x30,
                  "PC billboard constants");
    static_assert(offsetof(Group, first) == 0x40 && offsetof(Group, second) == 0x50, "PC leaf values");

    extern Group group;
    extern float offsetU; // 01200608
    extern float offsetV; // 0120060C
}

namespace BSShaderConstantNames
{
    // Only the label is shared with grass, which binds nine other rows.
    extern const char grouped[];
}
