#pragma once

#include "fnv_native_tasks.h"
#include <atomic>

class NiPoint3;
class Actor;
class NiAVObject;
class NiNode;
class TESObjectREFR;
class TESObjectWEAP;
class Character;
class ActiveEffect;
class BooleanFloatQuery;
class DismemberLimbTaskData;
#pragma pack(push, 8)
class TaskQueueInterface {
public:
    FnvTasks::Queue* m_pPrimaryTaskProcessor;
    FnvTasks::Queue* m_pSecondaryTaskProcessor;
    // Producers can observe the queue switch while the main thread is dispatching.
    std::atomic<FnvTasks::Queue*> m_pTaskQueueProcessor;
    std::atomic<unsigned long> m_uiTaskFlags; // Consumer's Windows thread ID, or zero.

    TaskQueueInterface(FnvTasks::Queue& primary, FnvTasks::Queue& secondary)
        : m_pPrimaryTaskProcessor(&primary), m_pSecondaryTaskProcessor(&secondary),
          m_pTaskQueueProcessor(&primary), m_uiTaskFlags(0) {}

    static TaskQueueInterface* GetSingleton();
    static TaskQueueInterface* GetInstance();
    void ProcessTaskQueue();
    NiPoint3& QueueActorAnimationTask(NiPoint3& akDest);
    static void CopyStringToBuffer(char* apBuffer, unsigned int auiSize, const char* apSource);
    void QueueActorDisarm(bool abCritical);
    void QueueReferenceStateTask(bool abOpen);
    void SetTaskFlagDWord(bool abSet, unsigned int auiMask);
    void SetTaskFlagWord(bool abSet, unsigned short ausMask);
    static void TaskUnpackFunc(const BSPackedTask&);
    void ProcessPackedTask(const BSPackedTask&);
    static void ThreadProcessInput(unsigned int);
    static void ThreadProcessSecondaryInput();

    void QueueActorMoveCharController(Actor* actor);
    void QueueHavokMove(TESObjectREFR* ref);
    void QueueHavokDetach(TESObjectREFR* ref);
    void QueueSet3DNull(TESObjectREFR* ref);
    void QueueActorSetPosition(Actor* actor, const NiPoint3* location);
    void QueueWeaponFire(TESObjectWEAP* weapon, TESObjectREFR* ref);
    void QueueParallelTaskProcessing();
    void QueueMorphControllerUpdate(NiAVObject* object);
    void QueueNodeAttach(NiAVObject* object, NiNode* parent, bool firstFree, bool update);
    void QueueNodeDetach(NiAVObject* object);
    void QueueBiped3DDetach(NiAVObject* object);
    void QueueSSNRemoveObject(NiAVObject* object, int index);
    void QueueObjectUpdate(NiAVObject* object);
    void QueueActorCreateBlood(Actor* target, BooleanFloatQuery* hit);
    void QueueActorHitMe(Actor* target, BooleanFloatQuery* hit);
    void QueueMobileObjectInitialize(TESObjectREFR* target);
    void QueueUpdateDestructibleObject(TESObjectREFR* ref, float damage, bool self);
    void QueueActorKill(Actor* actor, float* damage, DismemberLimbTaskData* data);
    void QueueActorMeleeAttack(Actor* actor, bool power, bool combat);
    void QueueActorKnockExplosion(Actor* actor, float x, float y, float z, float magnitude);
    void QueueHavokAdd(NiAVObject* object);
    void QueueHavokRemove(NiAVObject* object);
    void QueueHavokMotionChange(NiAVObject* object, int type);
    void QueueHavokInit(TESObjectREFR* ref);
    void QueueDismemberLimb(Actor* actor, int location, int limb, bool explode, bool spray);
    void QueueWaterObjectForAdd(TESObjectREFR* water, TESObjectREFR* object, float height);
    void QueueWaterObjectForRemove(TESObjectREFR* water, TESObjectREFR* object, float height);
    void QueueObstacleDoorOpen(TESObjectREFR* door);
    void QueueObstacleDoorClose(TESObjectREFR* door);
    void QueueCharacterReset3D(Character* actor);
    void QueueSetOpenState(TESObjectREFR* ref, bool open, bool snap);
    void QueueActorSetHavokWeapon(Actor* actor, bool constrain);
    void QueueWaterSplashEffects(float size, const NiPoint3* location);
    void QueueAddRipple(float size, const NiPoint3* location);
    void QueueActorTriggerPain(Actor* actor, bool voice, bool blur);
    void QueueActorApplyCriticalStage(Actor* actor);
    void QueueActorResetLoadedAnims(Actor* actor);
    void QueueDeleteActiveEffect(ActiveEffect* effect);
    void QueuePickedUpObjectRemoval(TESObjectREFR* ref, bool remove);
};
static_assert(sizeof(TaskQueueInterface) == 4 * sizeof(void*), "task queue interface");
#pragma pack(pop)

extern TaskQueueInterface* DAT_011df1a8;
