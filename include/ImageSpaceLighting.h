#pragma once

// The script, sky and shaders share these values. The renderer's
// preferences only seed the dimmers; they are not the live storage.
namespace ImageSpaceLighting
{
    extern float luminanceRamp;       // 011ad87c
    extern float skyTransitionRamp;   // 011ad880
    extern float lighting;            // 011f9184
    extern float grassDimmer;         // 011f9188
    extern float treeDimmer;          // 011f918c
    extern float sunlightDimmer;      // 011f9190
}
