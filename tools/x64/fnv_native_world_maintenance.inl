#include "fnv_world_maintenance.h"
#include "fnv_world_input.h"
#include "hkpSimulation.h"
#include "hkpSimulationIsland.h"

void hkpWorldOperationUtil_splitSimulationIslands(hkpWorld*);
void hkpWorldAgentUtil_warpTime(hkpSimulationIsland*, float, float, FnvWorld::ProcessInput*);

void hkpDefaultWorldMaintenanceMgr::Initialize(hkpWorld* world)
{
    world->m_simulation->m_currentTime = world->m_simulation->m_currentPsiTime = minTime;
}

void hkpDefaultWorldMaintenanceMgr::PerformMaintenance(hkpWorld* world, hkStepInfo& step)
{
    hkpWorldOperationUtil_splitSimulationIslands(world);
    PerformMaintenanceNoSplit(world, step);
}

void hkpDefaultWorldMaintenanceMgr::PerformMaintenanceNoSplit(hkpWorld* world, hkStepInfo& step)
{
    if (step.m_startTime.val() >= maxTime)
        ResetWorldTime(world, step);
}

// 00d0b3e0: snapshot first, since the caller can pass world->step.
void hkpDefaultWorldMaintenanceMgr::ResetWorldTime(hkpWorld* world, hkStepInfo& step)
{
    const auto change = FnvWorld::TimeShift::Rebase(world->step, step, minTime);
    const float shift = change.delta;
    auto* simulation = world->m_simulation;
    simulation->m_currentTime += shift;
    simulation->m_currentPsiTime = minTime;
    if (simulation->m_simulateUntilTime != -1.f)
        simulation->m_simulateUntilTime += shift;

    auto* input = static_cast<FnvWorld::ProcessInput*>(world->m_collisionInput);
    auto& active = world->m_activeSimulationIslands;
    for (int i = 0; i < active.m_iElementCount; ++i) {
        auto* island = static_cast<hkpSimulationIsland*>(active.m_data[i]);
        for (int j = 0; j < island->m_iActorEntryCount; ++j)
            island->m_kActorEntries[j]->m_motion.m_kMotionState.m_kSweptTransform.m_centerOfMass0.w += shift;
        hkpWorldAgentUtil_warpTime(island, change.oldEnd, world->step.m_endTime.val(), input);
    }
    simulation->shiftTime(shift);
    step = input->m_pStepInfo = world->step;
}
