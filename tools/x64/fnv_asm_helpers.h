#pragma once

#include "fnv_x64.h"
#include <math.h>

inline void fnv_SinCos(float angle, float& sine, float& cosine)
{
    const float s = sinf(angle);
    const float c = cosf(angle);
    sine = s;
    cosine = c;
}

inline int fnv_FloatToInt(float value)
{
    const double rounded = nearbyint(static_cast<double>(value));
    if (rounded >= -2147483648.0 && rounded <= 2147483647.0)
        return static_cast<int>(rounded);
    return (-2147483647 - 1);
}

template <class Point, class Matrix>
inline void fnv_TransformPointBatch(unsigned int count, const Point* source, Point* target,
                                    const Matrix* matrix, float tx, float ty, float tz)
{
    // The packed point and matrix formats contain three and nine floats.
    static_assert(sizeof(Point) == 3 * sizeof(float) || sizeof(Point) == sizeof(float),
                  "The packed transform expects three floats per point");
    static_assert(sizeof(Matrix) == 9 * sizeof(float) || sizeof(Matrix) == sizeof(float),
                  "The packed transform expects nine floats per matrix");
    const auto* coefficients = reinterpret_cast<const float*>(matrix);
    const auto* input = reinterpret_cast<const float*>(source);
    auto* output = reinterpret_cast<float*>(target);
    for (; count; --count, input += 3, output += 3)
    {
        const float x = input[0];
        const float y = input[1];
        const float z = input[2];
        output[0] = coefficients[0] * x + coefficients[1] * y + coefficients[2] * z + tx;
        output[1] = coefficients[3] * x + coefficients[4] * y + coefficients[5] * z + ty;
        output[2] = coefficients[6] * x + coefficients[7] * y + coefficients[8] * z + tz;
    }
}

#define fnv_TransformVectors(n, src, dst, matrix) fnv_TransformPointBatch(n, src, dst, matrix, 0, 0, 0)
#define fnv_TransformPoints(n, src, dst, matrix, tx, ty, tz) fnv_TransformPointBatch(n, src, dst, matrix, tx, ty, tz)

inline int fnv_CpuidResult(int function, int reg)
{
    int registers[4];
    __cpuid(registers, function);
    return registers[reg];
}

#define fnv_ReadTicks64(ticks) ((ticks) = __rdtsc())
#define fnv_CpuidMaxExtended(result) ((result) = fnv_CpuidResult(static_cast<int>(0x80000000u), 0))
#define fnv_CpuidLegacyExtended(result) ((result) = fnv_CpuidResult(static_cast<int>(0x80000001u), 3))
#define fnv_CpuidFeatures(result) ((result) = fnv_CpuidResult(1, 3))
#define fnv_Breakpoint() __debugbreak()

template <class Point>
inline void fnv_AddWeightedPoint(Point* target, const float* source, float weight)
{
    auto* output = reinterpret_cast<float*>(target);
    for (unsigned int axis = 0; axis < 3; ++axis)
        output[axis] += source[axis] * weight;
}
