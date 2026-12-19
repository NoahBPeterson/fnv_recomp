#pragma once

#include <cstring>

// PC 0x011f4aa8. NiMain owns the table between its startup and shutdown.
extern unsigned int* NiPoint3_ms_pSqrtTable;
unsigned int* __cdecl BuildSqrtLut();

namespace NiPoint3Sqrt
{
    inline float Length(float x, float y, float z)
    {
        // The x87 callers store the sum to a float before extracting its bits.
        const float squared = static_cast<float>(double(x) * x + double(y) * y + double(z) * z);
        unsigned bits;
        std::memcpy(&bits, &squared, sizeof(bits));
        if (!bits)
            return 0.0f;

        // Use the top seven mantissa bits and the parity of the unbiased
        // exponent. Halve the exponent before rebiasing, rounding down even
        // when the input is less than one.
        const unsigned exponent = bits >> 23;
        const unsigned index = ((bits >> 16) & 0x7f) | (((exponent - 127) & 1) << 7);
        bits = NiPoint3_ms_pSqrtTable[index] | (((exponent + 127) >> 1) << 23);
        float length;
        std::memcpy(&length, &bits, sizeof(length));
        return length;
    }

    inline float InverseLength(float x, float y, float z)
    {
        const float length = Length(x, y, z);
        return length == 0.0f ? 0.0f : 1.0f / length;
    }
}
