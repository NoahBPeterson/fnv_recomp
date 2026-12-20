#pragma once

#include "NiAnimationKey.h"
#include "NiPoint3.h"
#include "NiQuaternion.h"

// The key type selects a callback; stride also includes any tangents or control points.
// Insertion samples the old track before releasing it. The time is always at byte 0.
namespace NiTrackSampling
{
    NiPoint3 Position(float time, const void* keys, NiAnimationKey::KeyType type, unsigned count, unsigned char stride);
    NiQuaternion Rotation(float time, const void* keys, NiAnimationKey::KeyType type, unsigned count, unsigned char stride);
    void FillRotations(void* keys, unsigned count, unsigned char stride);
}
