#pragma once

#include "fnv_world_config.h"
#include "hkpCollisionQualityInfo.h"

namespace FnvWorld {
static_assert(sizeof(hkpCollisionQualityInfo) == 0x40);
static_assert(offsetof(hkpCollisionQualityInfo, m_constraintPriority) == 0x3c);

// 00cfb570 fills seven records starting at PC +1c60. The lookup at
// 00d10840 indexes from +1c20, reserving zero for disabled pairs.
inline void SetCollisionQuality(hkpCollisionQualityInfo (&records)[8], char (&grid)[10][10],
                                const hkpWorldCinfo& c, float gravity, int simulation)
{
    constexpr char levels[10][10] = {
        {0, 0, 1, 2, 4, 5, 4, 1, 6, 3},
        {0, 0, 1, 1, 3, 3, 3, 1, 3, 3},
        {1, 1, 1, 1, 1, 1, 3, 1, 1, 1},
        {2, 1, 1, 1, 1, 1, 3, 1, 1, 1},
        {4, 3, 1, 1, 1, 3, 3, 1, 3, 3},
        {5, 3, 1, 1, 3, 3, 3, 1, 3, 3},
        {4, 3, 3, 3, 3, 3, 3, 1, 3, 3},
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
        {6, 3, 1, 1, 3, 3, 3, 1, 3, 3},
        {3, 3, 1, 1, 3, 3, 3, 1, 3, 3}
    };
    const bool continuous = simulation >= hkpWorldCinfo::SIMULATION_TYPE_CONTINUOUS;
    const float speed = c.m_expectedMaxLinearVelocity;
    const float counts[] = {
        c.m_numToisTillAllowedPenetrationSimplifiedToi, c.m_numToisTillAllowedPenetrationToi,
        c.m_numToisTillAllowedPenetrationToiHigher, c.m_numToisTillAllowedPenetrationToiForced
    };
    if (continuous) {
        if (!(speed > 0.f))
            throw std::invalid_argument("invalid collision speed");
        for (float count : counts)
            if (!(count > 1.f))
                throw std::invalid_argument("invalid time-of-impact count");
    }
    std::memcpy(grid, levels, sizeof(levels));
    auto* q = records + 1;
    auto& base = q[0];
    const float delta = c.m_expectedMinPsiDeltaTime;
    const float drop = static_cast<float>(gravity * .5 * delta * delta);
    base.m_keepContact = c.m_collisionTolerance;
    base.m_create4dContact = c.m_collisionTolerance;
    base.m_createContact = c.m_contactPointGeneration >= 1 ? -drop : c.m_collisionTolerance;
    base.m_manifoldTimDistance = c.m_contactPointGeneration == 2 ? -2.f * drop : c.m_collisionTolerance;
    base.m_useContinuousPhysics = 0;
    base.m_useSimpleToiHandling = false;
    base.m_minSeparation = base.m_minExtraSeparation = -5e19f;
    base.m_toiSeparation = base.m_toiExtraSeparation = -1e19f;
    base.m_toiAccuracy = 5e18f;
    base.m_maxContraintViolation = 3.40282e38f;
    base.m_minSafeDeltaTime = base.m_minAbsoluteSafeDeltaTime = base.m_minToiDeltaTime = 1.f;
    base.m_constraintPriority = 1;
    base.m_enableToiWeldRejection = c.m_enableToiWeldRejection;
    q[6] = base;
    q[6].m_manifoldTimDistance = q[6].m_createContact = c.m_collisionTolerance;
    constexpr unsigned short priorities[] = {3, 3, 4, 5};
    for (int i = 0; i < 4; ++i) {
        auto& record = q[i + 1];
        record = base;
        if (!continuous)
            continue;
        const bool forced = i == 3;
        const double extra = counts[i] - 1.;
        record.m_minSeparation = forced ? -.4f : -.5f;
        record.m_minExtraSeparation = static_cast<float>((forced ? -.5999999940395355 : -.5) / extra);
        record.m_toiSeparation = forced ? -.2f : -.25f;
        record.m_toiExtraSeparation = static_cast<float>((forced ? -.41999998867511756 : -.3499999940395355) / extra);
        record.m_toiAccuracy = -.3f * record.m_toiExtraSeparation;
        record.m_maxContraintViolation = -record.m_minExtraSeparation;
        record.m_minSafeDeltaTime = 5.f / speed;
        record.m_minAbsoluteSafeDeltaTime = .005f / speed;
        record.m_minToiDeltaTime = record.m_maxContraintViolation * (i < 2 ? 2.f : 1.f) / speed;
        record.m_constraintPriority = priorities[i];
        record.m_useContinuousPhysics = 1;
        record.m_useSimpleToiHandling = i == 0;
    }
    q[5] = q[4];
    q[5].m_manifoldTimDistance = q[5].m_createContact = c.m_collisionTolerance;
}
}
