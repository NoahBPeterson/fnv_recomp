#pragma once

#include "MemoryManager.h"
#include "NiTrackCallbacks.h"
#include "NiTrackInsertion.h"
#include "NiTrackRecords.h"
#include "NiTrackSampling.h"
#include <climits>
#include <cstring>
#include <new>
#include <type_traits>

extern MemoryManager g_memoryManager;

namespace NiTrackSampling
{
    // PC arrays have a four-byte element count followed by the first timestamp.
    // This is the same allocation released by the existing key deletion callbacks.
    template<class Key>
    Key* AllocateNumericKeys(unsigned count)
    {
        static_assert(alignof(Key) == sizeof(unsigned) && sizeof(Key) <= UCHAR_MAX, "numeric key stride");
        static_assert(std::is_trivially_copyable<Key>::value, "key arrays must support byte moves");
        if (count > (UINT_MAX - sizeof(unsigned)) / sizeof(Key))
            return nullptr;
        auto* block = static_cast<unsigned char*>(g_memoryManager.Allocate(sizeof(unsigned) + count * sizeof(Key)));
        if (!block)
            return nullptr;
        ::new (block) unsigned(count);
        // Default initialization is intentional (not value initialization).
        return ::new (block + sizeof(unsigned)) Key[count];
    }

    template<class Key, class Init>
    bool InsertKey(float time, void** data, unsigned* count, Init initialize, FillCallback fill = nullptr)
    {
        constexpr unsigned char stride = sizeof(Key);
        auto* old = static_cast<Key*>(*data);
        unsigned index;
        if (!NiAnimationKey::FindKeyIndex(time, old, *count, index, stride))
            return false;

        if (*count >= (UINT_MAX - sizeof(unsigned)) / stride)
            throw std::bad_array_new_length();
        const unsigned nextCount = *count + 1;
        auto* keys = AllocateNumericKeys<Key>(nextCount);
        if (!keys)
            throw std::bad_alloc();
        if (index)
            std::memmove(keys, old, index * stride);
        if (index < *count)
            std::memmove(keys + index + 1, old + index, (*count - index) * stride);

        // The sample and Bezier adjustments use the original (not yet expanded) curve.
        try {
            initialize(keys, index, old, *count);
        } catch (...) {
            NiStepPosKey_DeleteArray(keys);
            throw;
        }
        *count = nextCount;
        NiStepPosKey_DeleteArray(old);
        *data = keys;
        if (fill)
            fill(keys, nextCount, stride);
        return true;
    }
}
