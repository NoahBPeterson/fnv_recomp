#pragma once

#include "NiPoint3.h"
#include <cstddef>

struct NiSegment
{
    NiPoint3 m_kOrigin;
    NiPoint3 m_kDirection;

    NiPoint3 GetPoint(float parameter) const;
    bool operator==(const NiSegment& other) const;
};

struct NiCapsule
{
    NiSegment m_kSegment;
    float m_fRadius;

    bool operator==(const NiCapsule& other) const;
};

static_assert(sizeof(NiSegment) == 0x18 && offsetof(NiSegment, m_kDirection) == 0xc &&
              sizeof(NiCapsule) == 0x1c && offsetof(NiCapsule, m_fRadius) == 0x18,
              "PC capsule segment layout");

float __cdecl DistanceSquaredToSegment(const NiPoint3& point, const NiSegment& segment, float& parameter);
float __cdecl NiSqrDistance_Compute(const NiSegment& first, const NiSegment& second, float& s, float& t);
