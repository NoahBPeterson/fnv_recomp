#pragma once

#include "hkReferencedObject.h"
#include "hkStepInfo.h"

class hkpWorld;

namespace FnvWorld {
struct TimeShift
{
    float oldEnd, delta;

    static TimeShift Rebase(hkStepInfo& world, const hkStepInfo& previous, float minimum)
    {
        const float start = previous.m_startTime.val();
        const float end = previous.m_endTime.val();
        world.set(minimum, minimum + (end - start));
        return {end, minimum - start};
    }
};
}

// 00d0b250, 00d0b230, 00d0b280, 00d0b350. The clock is rebased before
// integrating a step, not by changing the length of the physics step.
struct hkpDefaultWorldMaintenanceMgr : hkReferencedObject
{
    virtual void Initialize(hkpWorld* world);
    virtual void PerformMaintenance(hkpWorld* world, hkStepInfo& step);
    virtual void PerformMaintenanceNoSplit(hkpWorld* world, hkStepInfo& step);
    void ResetWorldTime(hkpWorld* world, hkStepInfo& step);

    float minTime = 33.f;
    float maxTime = 63.f;
};
static_assert(sizeof(hkpDefaultWorldMaintenanceMgr) == (sizeof(void*) == 4 ? 16 : 24));
