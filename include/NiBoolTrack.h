#pragma once

#include "NiAnimationKey.h"
#include <cfloat>
#include <cstring>

namespace NiTrackSampling
{
    // The value at +4 is a byte, not a C++ bool. Not every consumer
    // normalizes it. Typed arrays and packed key views share this prefix.
    inline float BoolKeyTime(const unsigned char* key)
    {
        float time;
        std::memcpy(&time, key, sizeof(time));
        return time;
    }

    using BoolInterpolator = void (__cdecl*)(float, const NiAnimationKey*, const NiAnimationKey*, void*);
    void __cdecl InterpolateStepBool(float t, const NiAnimationKey* left, const NiAnimationKey* right, void* out);
    unsigned char __cdecl SampleBool(float time, const void* keys, unsigned type, unsigned count,
                                     unsigned* last, unsigned char stride);
    unsigned char __cdecl SampleBoolDefault(float time, const void* keys, unsigned type, unsigned count,
                                            unsigned char stride);
    bool __cdecl InsertStepBool(float time, void** data, unsigned* count);
}
