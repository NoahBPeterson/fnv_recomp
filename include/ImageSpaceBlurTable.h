#pragma once

#include <stddef.h>

// PC 011ADBC8. Setup for radius 7 includes the four live words immediately
// before the kernel. Model that range explicitly, not as kernel[-1].
struct ImageSpaceBlurTable
{
    unsigned int textureDimension;
    float shaderToneA;
    float shaderToneB;
    float brightPassScale;
    float kernel[15][4];

    const float* SetupData(int radius) const
    {
        // 00BA470D: 011ADC28 - 16 * (radius - 1), for the seven blur effects.
        const unsigned char* start = reinterpret_cast<const unsigned char*>(this);
        return reinterpret_cast<const float*>(start + (7 - radius) * sizeof(kernel[0]));
    }

    static unsigned int SetupBytes(int radius)
    {
        return (2 * radius - 1) * 16u;
    }
};

static_assert(offsetof(ImageSpaceBlurTable, shaderToneA) == 4, "PC tone A");
static_assert(offsetof(ImageSpaceBlurTable, shaderToneB) == 8, "PC tone B");
static_assert(offsetof(ImageSpaceBlurTable, brightPassScale) == 12, "PC bright pass scale");
static_assert(offsetof(ImageSpaceBlurTable, kernel) == 0x10, "PC kernel");
static_assert(sizeof(ImageSpaceBlurTable) == 0x100, "blur table size");

extern ImageSpaceBlurTable g_imageSpaceBlurTable;
