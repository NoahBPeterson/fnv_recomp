#pragma once
#include "NiAnimationKey.h"
#include <cstring>

// All scalar tracks begin with a time/value pair. The registry determines
// the stride and the trailing fields (e.g. Bezier and TCB tangents).
class NiFloatKey : public NiAnimationKey
{
public:
    float m_fValue;

    static float InterpolatePosition(float time, const void* keys, KeyType type, unsigned int count,
                                     unsigned int& lastIndex, unsigned char keySize);
    static float GetValueAtTime(float time, const void* keys, KeyType type, unsigned int count,
                                unsigned char keySize);

private:
    // Track records need not be C++ subclasses of NiFloatKey.
    static NiFloatKey Prefix(const void* record)
    {
        NiFloatKey key;
        std::memcpy(&key, record, sizeof(key));
        return key;
    }
};
static_assert(sizeof(NiFloatKey) == 8, "float key time/value layout");
