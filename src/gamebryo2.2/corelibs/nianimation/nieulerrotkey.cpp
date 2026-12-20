
// src/gamebryo2.2/corelibs/nianimation/nieulerrotkey.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/nieulerrotkey.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "fnv_animation_keys.h"

// @fnv 0x00a3d540
void FnvKeys::EulerKey::SetChannelValues(void* x, unsigned xCount, unsigned xType,
                                          void* y, unsigned yCount, unsigned yType,
                                          void* z, unsigned zCount, unsigned zType)
{
    ClearFloatKeys();
    keys[0] = x; counts[0] = xCount; types[0] = xType;
    keys[1] = y; counts[1] = yCount; types[1] = yType;
    keys[2] = z; counts[2] = zCount; types[2] = zType;
    for (unsigned i = 0; i < 3; ++i) {
        last[i] = 0;
        strides[i] = counts[i] ? FnvKeys::registry.sizes[types[i]] : 0;
    }
}
