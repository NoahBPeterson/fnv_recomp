#pragma once

#include "PointStorage.h"

// In-memory records for the animation registry. Only the four components
// of a new rotation or color are initialized before the key is populated.
struct LinearPositionKey
{
    float time;
    PointStorage pos;
};
static_assert(sizeof(LinearPositionKey) == 16, "linear/step position stride");

struct BezierPositionKey {
    float time;
    PointStorage pos, in, out;
    float extra[6];
};
static_assert(sizeof(BezierPositionKey) == 64, "Bezier position key stride");

struct A2B1D0Vec {
    float x, y, z;
    A2B1D0Vec() {}
    A2B1D0Vec(float a, float b, float c) { x=a; y=b; z=c; }
    A2B1D0Vec operator-(const A2B1D0Vec& v) const { A2B1D0Vec r; r.x=x-v.x; r.y=y-v.y; r.z=z-v.z; return r; }
    A2B1D0Vec operator+(const A2B1D0Vec& v) const { return A2B1D0Vec(x+v.x,y+v.y,z+v.z); }
    A2B1D0Vec operator*(float f) const { return A2B1D0Vec(x*f,y*f,z*f); }
    A2B1D0Vec& operator*=(float f) { x*=f; y*=f; z*=f; return *this; }
};
struct TCBPositionKey {
    float time;
    A2B1D0Vec value;
    float tension, continuity, bias;
    A2B1D0Vec inTangent, outTangent, quadratic, cubic;
    void NiTCBPosKey_CalculateDVals(const A2B1D0Vec& ptSub1, const A2B1D0Vec& ptPlus1, float fPreLen, float fNextLen);
};
static_assert(sizeof(TCBPositionKey) == 76, "TCB position key stride");

struct BasicRotationKey
{
    float time;
    float rotation[4]{};
};
static_assert(sizeof(BasicRotationKey) == 20, "linear/step rotation stride");

struct BezierRotationKey
{
    float time;
    float rotation[4]{};
    float intermediate[4];
};
static_assert(sizeof(BezierRotationKey) == 36, "Bezier rotation key stride");

struct TCBRotationKey
{
    float time;
    float rotation[4]{};
    float tension, continuity, bias;
    float controls[8]; // outgoing WXYZ (+20h), incoming WXYZ (+30h)
    void CalculateDVals(const TCBRotationKey& previous, const TCBRotationKey& next);
};
static_assert(sizeof(TCBRotationKey) == 64, "TCB rotation key stride");

struct TrackColorKey
{
    float time;
    float color[4]{};
};
static_assert(sizeof(TrackColorKey) == 20, "color key stride");

struct TrackBoolKey
{
    float time;
    unsigned char value;
};
static_assert(sizeof(TrackBoolKey) == 8, "Boolean key stride");
