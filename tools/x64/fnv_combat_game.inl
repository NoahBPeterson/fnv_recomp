#include "fnv_combat_manager.inl"
#include "fnv_native_task_interface.h"
#include "GameTimerRecordGlobals.h"
#include "ActorCombatGroup.h"
#include "AutoMemContext.h"

#include "CombatTarget.h"

// Other translation units call these out of line. Emit their native
// specializations even when the optimizer inlines the manager's own calls.
template BSSimpleArray<Actor*, 1024>::BSSimpleArray();
template ActorCombatGroup** NiTMallocInterface<ActorCombatGroup*>::Allocate(unsigned);
template void NiTMallocInterface<ActorCombatGroup*>::Deallocate(ActorCombatGroup**);
template class NiTArray<ActorCombatGroup*, NiTMallocInterface<ActorCombatGroup*>>;
using LocalTargetMap = NiTMapBase<DFALL<NiTMapItem<Actor*, unsigned __int64>>, Actor*, unsigned __int64>;
template bool LocalTargetMap::GetAt(Actor*, unsigned __int64&) const;
template void* LocalTargetMap::GetFirstPos() const;
template void LocalTargetMap::GetNext(void*&, Actor*&, unsigned __int64&) const;
template void LocalTargetMap::SetAt(Actor*, unsigned __int64);
template bool LocalTargetMap::RemoveAt(Actor*);
bool AILinearTaskThreadManager_ShouldQueue3DTask();
float CombatTimer_GetTimer();
void CombatTimer_UpdateTimer(float);

namespace FnvCombat {
void DetachOnSceneThread(NiAVObject* object)
{
    if (!object || !object->m_pkParent)
        return;
    if (AILinearTaskThreadManager_ShouldQueue3DTask())
        TaskQueueInterface::GetInstance()->QueueNodeDetach(object);
    else
        Detach(object);
}

void AdvanceTimer(float delta) { CombatTimer_UpdateTimer(delta); }
float CurrentTime() { return CombatTimer_GetTimer(); }
void Update(bool paused) { g_011f1958->Update(paused); }
void UpdateCombatants() { g_011f1958->UpdateCombatants(); }
void UpdateMainThread(bool paused) { g_011f1958->UpdateMainThread(paused); }

}

#include "fnv_combat_group.h"

unsigned ActorCombatGroup::GetCount()
{
    return reinterpret_cast<FnvCombat::GroupPrefix*>(this)->members.iSize;
}
unsigned ActorCombatGroup::CombatGroup_GetMemberCount()
{
    return GetCount();
}
Actor* ActorCombatGroup::GetIntAt(int index)
{
    return reinterpret_cast<FnvCombat::GroupPrefix*>(this)->members.pBuffer[index].actor;
}

void CombatManager::Update(bool paused)
{
    AutoMemContext context(static_cast<MEM_CONTEXT>(0x2b), true, __FILE__, 0x8b);
    FnvCombat::Tick(*this, paused, g_timeGlobal.fDelta);
}
