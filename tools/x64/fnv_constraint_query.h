#pragma once

#include "fnv_world_solver.h"
#include "hkStepInfo.h"

class hkTransform;
class hkpVelocityAccumulator;
struct S88_Instance;

// PC 00cfa6e0, called from 00cf900a. Numeric step fields precede
// four native pointers. The vector at PC +50 must remain 16-byte aligned.
// The solver sets the per-body fields later when building the Jacobians.
struct alignas(16) S88_QueryIn
{
    float deltaTime, microstepTime, invDeltaTime;
    float frameTime, invFrameTime;
    float inverseIterations, inverseTotalSteps;
    unsigned reserved1c;
    float inverseDeltaTau, damping, inverseDeltaHalfTau;
    unsigned reserved2c;
    const hkpVelocityAccumulator* m_pBodyA;
    const hkpVelocityAccumulator* m_pBodyB;
    const hkTransform* m_kBodyALocalFrame;
    const hkTransform* m_kBodyBLocalFrame;
    float tau, solverDamping;
    unsigned reserved48[2];
    alignas(16) float maximumViolation[4];
    S88_Instance* m_pConstraintChainInstance;
    void* m_pByteBuffer;
    void* violatedConstraints;
    unsigned m_uiParameterA, m_uiParameterB;
    void* m_pUserData;
    unsigned char trailing[8];

    void Set(const FnvWorld::Solver& solver, const hkStepInfo& step, void* violations)
    {
        deltaTime = solver.deltaTime;
        microstepTime = solver.inverseMicrosteps * deltaTime;
        invDeltaTime = solver.invDeltaTime;
        frameTime = step.m_deltaTime;
        invFrameTime = step.m_invDeltaTime;
        inverseIterations = solver.inverseIterations;
        inverseTotalSteps = inverseIterations * solver.inverseMicrosteps;
        tau = solver.tau;
        solverDamping = solver.damping;
        violatedConstraints = violations;
        inverseDeltaTau = solver.tauOverDamping * invDeltaTime;
        damping = solver.damping;
        inverseDeltaHalfTau = solver.halfTauOverDamping * invDeltaTime;
        // movss from memory zeroes the three upper lanes.
        maximumViolation[0] = solver.maxViolationSquared;
        maximumViolation[1] = maximumViolation[2] = maximumViolation[3] = 0.f;
    }
};
static_assert(offsetof(S88_QueryIn, m_pBodyA) == 0x30);
static_assert(offsetof(S88_QueryIn, tau) == (sizeof(void*) == 4 ? 0x40 : 0x50));
static_assert(offsetof(S88_QueryIn, maximumViolation) == (sizeof(void*) == 4 ? 0x50 : 0x60));
static_assert(offsetof(S88_QueryIn, violatedConstraints) == (sizeof(void*) == 4 ? 0x68 : 0x80));
static_assert(sizeof(S88_QueryIn) == (sizeof(void*) == 4 ? 0x80 : 0xa0));
