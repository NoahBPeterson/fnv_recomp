#pragma once

class ImageSpaceEffectWaterFFT;

// Zero-initialized PC storage shared by render target sizing, generation,
// rendering and TESWater. The two adjacent flag bytes have different jobs.
namespace WaterFFT
{
    extern float inverseResolution; // 0120004C
    extern int iterations;           // 01200050
    extern int resolution;           // 01200054
    extern bool usePassFive;         // 01200058
    extern bool highResolution;      // 01200059
    extern float timeScale;          // 0120005C
    extern float amplitudeScale;     // 01200060
    extern float windDegrees;        // 01200064
    extern float windSpeed;          // 01200068
    extern ImageSpaceEffectWaterFFT* instance; // 0120006C

    constexpr double gravity = 9.81000041961669921875; // 010B7F30
    constexpr double frequencyStep = 0.0490873865783214569091796875; // 010B7F40
    constexpr float shaderScale = 4.0f; // 0101E570
    void Initialize(ImageSpaceEffectWaterFFT* effect, float& phase, float& step);
}

float __stdcall ImageSpaceEffectWaterFFT_Phillips(float kx, float ky);
