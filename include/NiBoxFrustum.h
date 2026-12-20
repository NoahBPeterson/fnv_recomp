#pragma once

#include "NiFrustumPlanes.h"

namespace NiBoxFrustum
{
// @fnv 0x0049da80
inline int WhichSide(const NiPlane& plane, const NiPoint3& p)
{
    const float d = static_cast<float>(double(plane.m_kNormal) * p.x + double(plane.y) * p.y +
                                       double(plane.z) * p.z - plane.m_fConstant);
    return d < 0 ? 2 : d > 0 ? 1 : 0;
}

// PC C37A00: the basis vectors are the columns of the rotation matrix.
// Each point is accumulated in X, Y, Z order, even for a flat box.
inline void OrientedVertices(const NiPoint3& center, const NiPoint3& extent,
                             const float (&basis)[3][3], NiPoint3* corners)
{
    NiPoint3 scaled[3];
    for (unsigned col = 0; col < 3; ++col)
    {
        scaled[col].x = basis[0][col];
        scaled[col].y = basis[1][col];
        scaled[col].z = basis[2][col];
        scaled[col] *= extent.components[col];
    }
    for (unsigned i = 0; i < 8; ++i)
    {
        NiPoint3 point = center;
        for (unsigned col = 0; col < 3; ++col)
        {
            NiPoint3 offset = scaled[col];
            if (i & (4u >> col))
                offset *= -1;
            point += offset;
        }
        corners[i] = point;
    }
}

// PC C37050: complete containment always checks all eight points.
inline bool Contained(const NiFrustumPlanes& planes, const NiPoint3 (&corners)[8])
{
    for (unsigned i = 0; i < 6; ++i)
    {
        if (!(planes.m_uiActivePlanes & (1u << i)))
            continue;
        for (const auto& corner : corners)
            if (WhichSide(planes.m_akCullingPlanes[i], corner) == 2)
                return false;
    }
    return true;
}

// C387F0 and C36F20: corner pairs differ in Z. With zero height only the odd member is tested.
inline bool Visible(const NiFrustumPlanes& planes, const NiPoint3 (&corners)[8], bool flat)
{
    for (unsigned i = 0; i < 6; ++i)
    {
        if (!(planes.m_uiActivePlanes & (1u << i)))
            continue;
        bool outside = true;
        for (unsigned j = flat ? 1 : 0; j < 8; j += flat ? 2 : 1)
        {
            if (WhichSide(planes.m_akCullingPlanes[i], corners[j]) != 2)
                outside = false;
        }
        if (outside)
            return false;
    }
    return true;
}
}
