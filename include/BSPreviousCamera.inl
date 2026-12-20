#pragma once

#include "BSPreviousCamera.h"
#include "NiCamera.h"

namespace BSPreviousCamera
{
    // C04B90 and BD66C0 project the saved direction, not a positional
    // difference. Use Gamebryo's wide products and round only the sums.
    struct Axes
    {
        NiPoint3 right, up, previous;

        explicit Axes(const NiCamera& camera)
        {
            const auto& r = camera.m_kWorld.m_Rotate.m_pEntry;
            right.x = r[0][2];
            right.y = r[1][2];
            right.z = r[2][2];
            up.x = r[0][1];
            up.y = r[1][1];
            up.z = r[2][1];
            previous = forward;
        }

        void Project(float& x, float& y)
        {
            NiPoint3 negativeUp;
            negativeUp.x = -up.x;
            negativeUp.y = -up.y;
            negativeUp.z = -up.z;
            x = right.DotProduct(previous);
            y = negativeUp.DotProduct(previous);
        }
    };
}
