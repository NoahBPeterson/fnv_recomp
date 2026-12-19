#pragma once
#include "fnv_collision_quality.h"
#include "hkStepInfo.h"
#include "hkpCollisionInput.h"

// 00c95a80: keep the base collision input and the process-only state
// together. 0x50 is the x86 size of the base, not a portable step offset.
namespace FnvWorld {
struct alignas(16) CastConfig
{
    float tolerance;
    int iterations;
    int reserved[2];
};

struct alignas(16) ProcessInput : hkpCollisionInput
{
    hkStepInfo m_pStepInfo;
    hkpCollisionQualityInfo* quality;
    unsigned spare;
    hkStepInfo* worldTime;
    bool deprecatedWelding, skipConfirmed;
    CastConfig* cast;

    void Init(const hkpWorldCinfo& c, hkpCollisionDispatcher* dispatcher,
              const hkpCollisionFilter* filter, const hkpConvexListFilter* convex,
              hkpCollisionQualityInfo* base, CastConfig& settings, hkStepInfo& time)
    {
        m_dispatcher = dispatcher;
        m_filter = filter;
        m_convexListFilter = convex;
        m_weldClosestPoints = 0;
        m_tolerance = c.m_collisionTolerance;
        m_createPredictiveAgents = unk18 = unk1C = spare = 0;
        m_pStepInfo.set(0.f, 0.f);
        quality = base;
        worldTime = &time;
        deprecatedWelding = c.m_enableDeprecatedWelding;
        skipConfirmed = c.m_allowToSkipConfirmedCallbacks;
        settings = {c.m_iterativeLinearCastEarlyOutDistance, c.m_iterativeLinearCastMaxIterations, {}};
        cast = &settings;
        const auto& box = c.m_broadPhaseWorldAabb;
        hkVector4 scale, low, high;
        for (unsigned i = 0; i < 3; ++i) {
            low.elements[i] = -box.m_kMinimumCorner.elements[i];
            const float span = box.m_kMaximumCorner.elements[i] + low.elements[i];
            if (!(span > 0.f) || !std::isfinite(span))
                throw std::invalid_argument("invalid broad-phase world extents");
            scale.elements[i] = (1.f / span) * 2147352576.f;
            high.elements[i] = low.elements[i] + span * 4.656897090171697e-10f;
        }
        low.w = high.w = scale.w = 0.f;
        m_aabb32Info.m_kAabbMin.m_vComponents = low.m_vComponents;
        m_aabb32Info.m_kAabbMaximum.m_vComponents = high.m_vComponents;
        m_aabb32Info.m_kAabbScale.m_vComponents = scale.m_vComponents;
    }
};
static_assert(offsetof(ProcessInput, m_pStepInfo) == (sizeof(void*) == 4 ? 0x50 : 0x60));
static_assert(offsetof(ProcessInput, quality) == (sizeof(void*) == 4 ? 0x60 : 0x70));
static_assert(sizeof(ProcessInput) == (sizeof(void*) == 4 ? 0x80 : 0xa0));
}
