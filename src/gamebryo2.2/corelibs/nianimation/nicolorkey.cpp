#include "../../../../include/NiTrackSampling.h"
#include "../../../../include/NiTrackRecords.h"
#include "fnv_animation_keys.h"
#include <cfloat>
#include <cstddef>
#include <cstring>

// @fnv 0x00a296c0
// NiColorKey::GenInterp. The caller supplies a nonempty track and a cursor
// into it. Only insertion uses the separate endpoint-clamping entry point.
NiColorA NiTrackSampling::Color(float time, const void* keys, NiAnimationKey::KeyType type,
                                unsigned count, unsigned& cursor, unsigned char stride)
{
    const auto* first = static_cast<const char*>(keys);
    NiColorA result;
    if (count == 1 || time == -FLT_MAX) {
        std::memcpy(&result, first + offsetof(TrackColorKey, color), sizeof(result));
        return result;
    }

    auto keyTime = [first, stride](unsigned index) {
        float t;
        std::memcpy(&t, first + index * stride, sizeof(t));
        return t;
    };
    unsigned lo = cursor;
    float begin = keyTime(lo);
    if (time < begin) {
        lo = 0;
        begin = keyTime(0);
    }
    unsigned hi = lo + 1;
    float end = 0.f;
    while (hi < count) {
        end = keyTime(hi);
        if (time <= end)
            break;
        lo = hi++;
        begin = end;
    }
    // The PC forms the ratio in x87 registers before passing a float.
    const float t = static_cast<float>((double(time) - begin) / (double(end) - begin));
    using Interpolate = void (__cdecl*)(float, const char*, const char*, void*);
    constexpr unsigned row = NiAnimationKey::COLORKEY * FnvKeys::Modes;
    auto sample = FnvKeys::View<Interpolate>{FnvKeys::Interpolate, row}[type];
    sample(t, first + lo * stride, first + hi * stride, &result);
    cursor = lo;
    return result;
}
