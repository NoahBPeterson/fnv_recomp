#pragma once

#include "NiBox.h"
#include "NiPlane.h"
#include <cmath>

namespace NiCollision
{
    // The PC rounds the dot product before subtracting the plane constant.
    // Use the normal as stored, without rescaling either side of the test.
    inline float HalfSpaceProjection(const NiPlane& plane, float x, float y, float z)
    {
        return static_cast<float>(double(plane.y) * y + double(plane.m_kNormal) * x + double(plane.z) * z);
    }

    inline float HalfSpaceProjection(const NiPlane& plane, const NiPoint3& v)
    {
        return HalfSpaceProjection(plane, v.x, v.y, v.z);
    }

    inline float HalfSpaceSpeed(const NiPlane& plane, const NiPoint3& v0, const NiPoint3& v1)
    {
        return HalfSpaceProjection(plane, v1.x - v0.x, v1.y - v0.y, v1.z - v0.z);
    }

    inline float HalfSpaceBoxRadius(const NiPlane& plane, const NiBox& box, float (&span)[3])
    {
        for (int i = 0; i < 3; ++i)
            span[i] = HalfSpaceProjection(plane, box.m_akAxis[i]) * box.m_afExtent[i];
        return static_cast<float>(double(std::fabs(span[1])) + std::fabs(span[0]) + std::fabs(span[2]));
    }
}
