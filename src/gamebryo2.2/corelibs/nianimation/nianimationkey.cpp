
// src/gamebryo2.2/corelibs/nianimation/nianimationkey.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/nianimationkey.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiAnimationKey.h"
#include "../../../../include/NiTrackInsertion.h"
#include "fnv_animation_keys.h"
#include <cstring>

// @fnv 0x00a3d930
void NiAnimationKey::GuaranteeKeyAtStartAndEnd(KeyContent content, KeyType type, void*& keys, unsigned& count,
                                               float start, float end)
{
    if (type == EULERKEY) {
        auto& euler = *static_cast<FnvKeys::EulerKey*>(keys);
        for (unsigned axis = 0; axis < 3; ++axis) {
            void* channel = euler.keys[axis];
            unsigned n = euler.counts[axis];
            const auto mode = static_cast<KeyType>(euler.types[axis]);
            if (n)
                GuaranteeKeyAtStartAndEnd(FLOATKEY, mode, channel, n, start, end);
            euler.keys[axis] = channel;
            euler.counts[axis] = n;
            euler.last[axis] = 0;
            euler.strides[axis] = FnvKeys::registry.sizes[mode];
        }
        return;
    }

    const unsigned slot = content * FnvKeys::Modes + type;
    const auto insert = FnvKeys::View<NiTrackSampling::InsertCallback>{FnvKeys::Insert, 0}[slot];
    if (count == 1) {
        float first;
        std::memcpy(&first, keys, sizeof(first));
        if (first == start)
            return;
    }
    insert(start, &keys, &count);
    insert(end, &keys, &count);
}

// @fnv 0x00a3d630
void NiAnimationKey::CopySequence(KeyContent content, KeyType type, const void* keys, unsigned count,
                                  float start, float end, void*& result, unsigned& resultCount)
{
    using Allocate = void* (__cdecl*)(unsigned);
    using CopyKey = void (__cdecl*)(void*, const void*);
    using Release = void (__cdecl*)(void*);
    constexpr FnvKeys::View<Allocate> allocate{FnvKeys::Allocate, 0};
    constexpr FnvKeys::View<Release> release{FnvKeys::Delete, 0};
    if (type == EULERKEY) {
        const auto& source = *static_cast<const FnvKeys::EulerKey*>(keys);
        void* channels[3]{};
        unsigned sizes[3]{};
        try {
            for (unsigned i = 0; i < 3; ++i)
                CopySequence(FLOATKEY, static_cast<KeyType>(source.types[i]), source.keys[i],
                             source.counts[i], start, end, channels[i], sizes[i]);

            // The outer Euler key exists even when the cropped channels are all empty.
            auto* dest = static_cast<FnvKeys::EulerKey*>(allocate[ROTKEY * FnvKeys::Modes + EULERKEY](1));
            result = dest;
            resultCount = 1;
            dest->SetChannelValues(channels[0], sizes[0], source.types[0],
                                   channels[1], sizes[1], source.types[1],
                                   channels[2], sizes[2], source.types[2]);
        } catch (...) {
            for (unsigned i = 0; i < 3; ++i)
                if (channels[i])
                    release[source.types[i]](channels[i]);
            throw;
        }
        return;
    }

    const unsigned slot = content * FnvKeys::Modes + type;
    const unsigned stride = FnvKeys::registry.sizes[slot];
    const auto* input = static_cast<const unsigned char*>(keys);
    const auto timeAt = [=](unsigned i) {
        float time;
        std::memcpy(&time, input + i * stride, sizeof(time));
        return time;
    };
    // PC scans twice: count first, then copy through the per-type callback.
    // The interval includes both endpoints, with no interpolation or fill pass.
    resultCount = 0;
    for (unsigned i = 0; i < count; ++i) {
        const float time = timeAt(i);
        if (time < start)
            continue;
        if (time > end)
            break;
        ++resultCount;
    }
    if (!resultCount) {
        result = nullptr;
        return;
    }
    auto* output = static_cast<unsigned char*>(allocate[slot](resultCount));
    result = output;
    const auto copy = FnvKeys::View<CopyKey>{FnvKeys::Copy, 0}[slot];
    resultCount = 0;
    for (unsigned i = 0; i < count; ++i) {
        const float time = timeAt(i);
        if (time < start)
            continue;
        if (time > end)
            break;
        auto* dest = output + resultCount * stride;
        copy(dest, input + i * stride);
        const float relative = time - start;
        std::memcpy(dest, &relative, sizeof(relative));
        ++resultCount;
    }
}
