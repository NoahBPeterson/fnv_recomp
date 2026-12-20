#pragma once

#include "NiTriangleTest.h"
#include "NiBoxBV.h"
#include <cmath>

namespace {
struct TriBoxVector
{
    float x, y, z;
    TriBoxVector()
    {}
    TriBoxVector(float a, float b, float c) : x(a), y(b), z(c)
    {}
    TriBoxVector operator-(const TriBoxVector& v) const
    {
        return TriBoxVector(x - v.x, y - v.y, z - v.z);
    }
    TriBoxVector operator^(const TriBoxVector& v) const
    {
        return TriBoxVector(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x);
    }
    float Dot(const TriBoxVector& v) const
    {
        return x * v.x + y * v.y + z * v.z;
    }
    TriBoxVector Cross(const TriBoxVector& pt) const
    {
        return TriBoxVector(y * pt.z - z * pt.y, z * pt.x - x * pt.z, x * pt.y - y * pt.x);
    }
    TriBoxVector operator+(const TriBoxVector& v) const
    {
        return TriBoxVector(x + v.x, y + v.y, z + v.z);
    }
    TriBoxVector& operator+=(const TriBoxVector& v)
    {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }
    float& operator[](int i) { return i == 0 ? x : i == 1 ? y : z; }
    const float& operator[](int i) const { return i == 0 ? x : i == 1 ? y : z; }
};
inline TriBoxVector ScaledBoxVector(float scale, const TriBoxVector& v)
{
    return TriBoxVector(scale * v.x, scale * v.y, scale * v.z);
}
inline TriBoxVector BoxVector(const NiPoint3& point)
{
    return TriBoxVector(point.x, point.y, point.z);
}
inline float TriBoxAbs(float value)
{
    return std::fabs(value);
}
}
