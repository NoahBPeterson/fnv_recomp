#pragma once
#include "hkpWorldCinfo.h"
#include "fnv_world_solver.h"
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace FnvWorld {
// 00c90b80. Defaults for the physics data loader, before game-specific
// gravity, simulation type and cell extents are applied.
inline void Defaults(hkpWorldCinfo& c)
{
    c.m_gravity.x = c.m_gravity.z = c.m_gravity.w = 0;
    c.m_gravity.y = -9.8f;
    c.m_broadPhaseQuerySize = 1024;
    c.m_contactRestingVelocity = 1.f;
    c.m_broadPhaseBorderBehaviour = hkpWorldCinfo::BROADPHASE_BORDER_ASSERT;
    c.m_mtPostponeAndSortBroadPhaseBorderCallbacks = false;
    for (int axis = 0; axis < 4; ++axis) {
        c.m_broadPhaseWorldAabb.m_kMinimumCorner.elements[axis] = axis == 3 ? 0.f : -500.f;
        c.m_broadPhaseWorldAabb.m_kMaximumCorner.elements[axis] = axis == 3 ? 0.f : 500.f;
    }
    c.m_useKdTree = c.m_useMultipleTree = false;
    c.m_treeUpdateType = hkpWorldCinfo::REBUILD_ACTIVE;
    c.m_autoUpdateKdTree = true;
    c.m_collisionTolerance = .1f;
    c.m_collisionFilter = nullptr;
    c.m_convexListFilter = nullptr;
    c.m_expectedMaxLinearVelocity = 200.f;
    c.m_sizeOfToiEventQueue = 250;
    c.m_expectedMinPsiDeltaTime = 1.f / 30.f;
    c.m_memoryWatchDog = nullptr;
    c.m_broadPhaseNumMarkers = 0;
    c.m_contactPointGeneration = hkpWorldCinfo::CONTACT_POINT_REJECT_MANY;
    c.m_allowToSkipConfirmedCallbacks = false;
    c.m_solverTau = .6f;
    c.m_solverDamp = 1.f;
    c.m_solverIterations = 4;
    c.m_solverMicrosteps = 1;
    c.m_maxConstraintViolation = 3.40282e38f;
    c.m_forceCoherentConstraintOrderingInSolver = false;
    c.m_snapCollisionToConvexEdgeThreshold = .524f;
    c.m_snapCollisionToConcaveEdgeThreshold = .698f;
    c.m_enableToiWeldRejection = c.m_enableDeprecatedWelding = false;
    c.m_iterativeLinearCastEarlyOutDistance = .01f;
    c.m_iterativeLinearCastMaxIterations = 20;
    c.m_deactivationNumInactiveFramesSelectFlag0 = 0;
    c.m_deactivationNumInactiveFramesSelectFlag1 = 0;
    c.m_deactivationIntegrateCounter = 0;
    c.m_shouldActivateOnRigidBodyTransformChange = true;
    c.m_deactivationReferenceDistance = .02f;
    c.m_toiCollisionResponseRotateNormal = .2f;
    c.m_maxSectorsPerCollideTask = 4;
    c.m_processToisMultithreaded = true;
    c.m_maxEntriesPerToiCollideTask = 8;
    c.m_maxNumToiCollisionPairsSinglethreaded = 1;
    c.m_numToisTillAllowedPenetrationSimplifiedToi = 3.f;
    c.m_numToisTillAllowedPenetrationToi = 3.f;
    c.m_numToisTillAllowedPenetrationToiHigher = 4.f;
    c.m_numToisTillAllowedPenetrationToiForced = 20.f;
    c.m_enableDeactivation = c.m_enableSimulationIslands = true;
    c.m_simulationType = hkpWorldCinfo::SIMULATION_TYPE_CONTINUOUS;
    c.m_minDesiredIslandSize = 64;
    c.m_processActionsInSingleThread = true;
    c.m_allowIntegrationOfIslandsWithoutConstraintsInASeparateJob = false;
    c.m_frameMarkerPsiSnap = .0001f;
    c.m_fireCollisionCallbacks = false;
}

// 00c681c0, 00552dc0, 00554010. These changes belong to game cells
// only; they must not overwrite a serialized world's parameters.
inline void CellConfig(hkpWorldCinfo& c, float side, int simulation, float delta)
{
    Defaults(c);
    c.m_gravity.y = 0.f;
    c.m_gravity.z = -9.81f * 10.f;
    c.m_contactRestingVelocity = 3.40282e38f;
    c.m_broadPhaseBorderBehaviour = hkpWorldCinfo::BROADPHASE_BORDER_DO_NOTHING;
    for (unsigned i = 0; i < 4; ++i)
    {
        c.m_broadPhaseWorldAabb.m_kMinimumCorner.elements[i] = -.5f * side;
        c.m_broadPhaseWorldAabb.m_kMaximumCorner.elements[i] = .5f * side;
    }
    c.m_collisionTolerance = 1.f;
    c.m_expectedMinPsiDeltaTime = delta;
    c.m_shouldActivateOnRigidBodyTransformChange = false;
    c.m_simulationType = static_cast<hkInt8>(simulation);
}

inline unsigned short HighWord(float value)
{
    unsigned bits;
    static_assert(sizeof(bits) == sizeof(value));
    std::memcpy(&bits, &value, sizeof(bits));
    return static_cast<unsigned short>(bits >> 16);
}

// 00c90e60 and the six sleep thresholds in 00c95a80. A zero gravity
// vector is valid; only the solver's normalization uses the 9.81 fallback.
inline float ConfigureSolver(Solver& out, const hkpWorldCinfo& c)
{
    if (c.m_solverIterations <= 0 || c.m_solverMicrosteps <= 0 ||
        c.m_solverTau == 0.f || c.m_solverDamp == 0.f)
        throw std::invalid_argument("invalid Havok solver parameters");
    out = {};
    out.scale = 1.f;
    out.tau = c.m_solverTau;
    out.halfTau = .5f * out.tau;
    out.damping = c.m_solverDamp;
    out.dampingOverTau = out.damping / out.tau;
    out.dampingOverHalfTau = out.damping / out.halfTau;
    out.tauOverDamping = out.tau / out.damping;
    out.halfTauOverDamping = out.halfTau / out.damping;
    for (unsigned i = 0; i < 4; ++i) {
        out.tauOverDamping4[i] = out.tauOverDamping;
        out.dampingOverTau4[i] = out.dampingOverTau;
    }
    out.restingVelocity = c.m_contactRestingVelocity;
    out.iterations = c.m_solverIterations;
    out.microsteps = c.m_solverMicrosteps;
    out.inverseIterations = 1.f / out.iterations;
    out.inverseMicrosteps = 1.f / out.microsteps;
    out.coherent = c.m_forceCoherentConstraintOrderingInSolver;
    out.inactive0 = c.m_deactivationNumInactiveFramesSelectFlag0;
    out.inactive1 = c.m_deactivationNumInactiveFramesSelectFlag1;
    out.integrateCounter = c.m_deactivationIntegrateCounter;
    out.maxViolationSquared = c.m_maxConstraintViolation * c.m_maxConstraintViolation;
    const auto& g = c.m_gravity;
    const float norm = std::sqrt(g.x*g.x + g.y*g.y + g.z*g.z);
    const float gravity = norm != 0.f ? norm : 9.81f;
    constexpr float thresholds[] = {0x1p-23f, 0x1p-23f, .01f, .017f, .02f, .025f};
    constexpr float speeds[] = {0.f, 0.f, .08f, .2f, .3f, .4f};
    const float step = out.inverseIterations * .016f;
    const float d = c.m_deactivationReferenceDistance;
    for (int i = 0; i != 6; ++i) {
        auto& tier = out.tiers[i];
        const float threshold = gravity * thresholds[i];
        const float speed = speeds[i];
        tier.inverseThreshold = 1.f / threshold;
        tier.inverseVelocity = 1.f / (threshold * (gravity * .1f));
        tier.damping = 1.f - step * ((speed * gravity) / threshold);
        tier.time = speed > 0.f ? step / speed : 2.126762511484785e37f;
        tier.distanceSquared = d * d;
        tier.radiusSquared = (4.f * d) * (4.f * d);
        tier.distanceHalf = HighWord((2.f * d) * (2.f * d));
        tier.radiusHalf = HighWord((8.f * d) * (8.f * d));
    }
    return gravity;
}
}
