#pragma once
#include <cstddef>

namespace FnvWorld {
// PC 00c95a80: no pointers in the solver block. Preserve the four-lane
// vector boundaries even when an including file has a different packing.
struct Deactivation
{
    float inverseThreshold, inverseVelocity, damping, time;
    float distanceSquared, radiusSquared;
    unsigned short distanceHalf, radiusHalf;
};

struct alignas(16) Solver
{
    float scale, tau, damping, halfTau;
    float gravityPerStep[4], gravityPerFrame[4], tauOverDamping4[4], dampingOverTau4[4];
    float dampingOverTau, tauOverDamping, dampingOverHalfTau, halfTauOverDamping;
    float restingVelocity;
    Deactivation tiers[6];
    float deltaTime, invDeltaTime;
    int iterations, microsteps;
    float inverseMicrosteps, inverseIterations;
    unsigned char coherent, inactive0, inactive1, integrateCounter;
    float maxViolationSquared;
    unsigned char alignmentPad[4];

    void SetStep(float dt, float inverse)
    {
        deltaTime = inverseIterations * dt;
        invDeltaTime = iterations * inverse;
    }

    void Integrate(float dt, float inverse, const float (&gravity)[4])
    {
        SetStep(dt, inverse);
        for (unsigned i = 0; i < 4; ++i) {
            gravityPerStep[i] = deltaTime * gravity[i];
            gravityPerFrame[i] = dt * gravity[i];
        }
    }

    void AdvanceDeactivation()
    {
        const unsigned frame = ++integrateCounter;
        if ((frame & 7) == 4) inactive0 ^= 1;
        if ((frame & 7) == 0) inactive0 ^= 2;
        if ((frame & 15) == 0) {
            inactive1 = static_cast<unsigned char>(1 - inactive1);
            integrateCounter = 0;
        }
    }
};
static_assert(sizeof(Deactivation) == 28);
static_assert(sizeof(Solver) == 0x130);
static_assert(offsetof(Solver, tiers) == 0x64);
static_assert(offsetof(Solver, deltaTime) == 0x10c);
static_assert(offsetof(Solver, iterations) == 0x114);
static_assert(offsetof(Solver, inactive0) == 0x125);
static_assert(offsetof(Solver, maxViolationSquared) == 0x128);
}
