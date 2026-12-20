#pragma once

#include "NiPoint3.h"

class NiCamera;

// Shared by renderer setup, the frame loop, ImageSpaceManager and the
// full-screen effect. The HDR parameter is independent of the blur amount.
namespace ImageSpaceBlur
{
    extern unsigned char enabled; // 011f94a9: bUseFakeFullScreenMotionBlur
    extern float hdrScale;        // 012003c8
    extern bool cameraChanged;     // 012003cc
    extern float amount;           // 012003d0
    extern float doubleVision;     // 01202400: independent of fullscreen blur
    extern NiPoint3 direction;     // 012003d4: previous camera forward vector
    extern NiPoint3 location;      // 012003e0: previous camera position

    inline bool HasCameraMotion()
    {
        return (direction.x != NiPoint3::UNIT_ALL.x || direction.y != NiPoint3::UNIT_ALL.y ||
                direction.z != NiPoint3::UNIT_ALL.z) && cameraChanged && enabled;
    }
}

void __cdecl ImageSpaceEffectFullScreenBlur_CheckCamera(const NiCamera* camera);
int ImageSpaceEffectFullScreenBlur_IsActive();
