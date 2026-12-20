
// src/gamebryo2.2/corelibs/nimain/nimath.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nimain/nimath.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "NiTrigTables.h"
#include <math.h>

float DAT_011f52e0[512];
float DAT_011f4ae0[512];

// 011AB3FC is a float, 0109E268 a double. A813C0 rounds the
// accumulator back to single precision after each increment.
static constexpr float g_fTwoPi = 6.2831854820251465f;
static constexpr double g_fAngleStep = 1.0 / 512;

// @fnv 0x00a813c0
// pdb: CreateSinTable | NiMath.obj | retail, call graph, high
// pdb locals: fangle, I
void InitTrigTables()
{
    float fAngleDifference = 0.0f;
    double fStep = g_fTwoPi * g_fAngleStep;

    for (unsigned int i = 0; i < 512; i++)
    {
        DAT_011f52e0[i] = sinf(fAngleDifference);
        DAT_011f4ae0[i] = cosf(fAngleDifference);
        fAngleDifference = (float)(fAngleDifference + fStep);
    }
}
