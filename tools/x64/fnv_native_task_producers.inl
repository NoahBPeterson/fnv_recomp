// PC TaskQueueInterface: match the lane types read by TaskUnpackFunc.
// The asynchronous scene operations retain their operands until dispatch;
// Havok detach (0x2a) instead queues a form ID for a later lookup.
#include <intrin.h>
#include "fnv_native_allocator.h"

static_assert(sizeof(void*) != 4 || offsetof(BooleanFloatQuery, BackgroundTask) == 0x60,
              "HitData reference count");
// PC 0087adf0 / 0087cea0. The counter follows the pointer-bearing fields.
void BooleanFloatQuery::IncRefCount() {
    _InterlockedIncrement(&BackgroundTask);
}
void BooleanFloatQuery::DecRefCount() {
    if (!_InterlockedDecrement(&BackgroundTask))
        FnvMemory::Free(this);
}

void TaskQueueInterface::QueueHavokDetach(TESObjectREFR* ref) {
    ProcessPackedTask(FnvTasks::Make(0x2a, ref->iFormID));
}

void TaskQueueInterface::QueueActorSetPosition(Actor* actor, const NiPoint3* location) {
    ProcessPackedTask(FnvTasks::Make(0x21, actor, location->x, location->y, location->z));
}

void TaskQueueInterface::QueueMorphControllerUpdate(NiAVObject* object) {
    object->NiRefObject::IncRefCount();
    ProcessPackedTask(FnvTasks::Make(0x06, object));
}
void TaskQueueInterface::QueueNodeAttach(NiAVObject* object, NiNode* parent, bool firstFree, bool update) {
    object->NiRefObject::IncRefCount();
    parent->NiRefObject::IncRefCount();
    ProcessPackedTask(FnvTasks::Make(0x07, object, parent, firstFree, update));
}
void TaskQueueInterface::QueueNodeDetach(NiAVObject* object) {
    if (!object) return;
    object->NiRefObject::IncRefCount();
    ProcessPackedTask(FnvTasks::Make(0x08, object));
}
void TaskQueueInterface::QueueBiped3DDetach(NiAVObject* object) {
    if (!object) return;
    object->NiRefObject::IncRefCount();
    ProcessPackedTask(FnvTasks::Make(0x2f, object));
}
void TaskQueueInterface::QueueSSNRemoveObject(NiAVObject* object, int index) {
    if (!object) return;
    object->NiRefObject::IncRefCount();
    ProcessPackedTask(FnvTasks::Make(0x09, object, index));
}
void TaskQueueInterface::QueueObjectUpdate(NiAVObject* object) {
    if (!object) return;
    object->NiRefObject::IncRefCount();
    ProcessPackedTask(FnvTasks::Make(0x0a, object));
}
void TaskQueueInterface::QueueActorCreateBlood(Actor* target, BooleanFloatQuery* hit) {
    if (!hit) return;
    hit->IncRefCount();
    ProcessPackedTask(FnvTasks::Make(0x0b, target, hit));
}
void TaskQueueInterface::QueueActorHitMe(Actor* target, BooleanFloatQuery* hit) {
    if (!hit) return;
    hit->IncRefCount();
    ProcessPackedTask(FnvTasks::Make(0x11, target, hit));
}
void TaskQueueInterface::QueueMobileObjectInitialize(TESObjectREFR* target) {
    if (target && target->IsExplosion())
        ProcessPackedTask(FnvTasks::Make(0x0c, target));
}

void TaskQueueInterface::QueueHavokAdd(NiAVObject* object) {
    if (!object) return;
    object->NiRefObject::IncRefCount();
    ProcessPackedTask(FnvTasks::Make(0x13, object));
}
void TaskQueueInterface::QueueHavokRemove(NiAVObject* object) {
    if (!object) return;
    object->NiRefObject::IncRefCount();
    ProcessPackedTask(FnvTasks::Make(0x14, object));
}
void TaskQueueInterface::QueueHavokMotionChange(NiAVObject* object, int type) {
    if (!object) return;
    object->NiRefObject::IncRefCount();
    ProcessPackedTask(FnvTasks::Make(0x22, object, type));
}

void TaskQueueInterface::QueueWaterSplashEffects(float size, const NiPoint3* location) {
    ProcessPackedTask(FnvTasks::Make(0x24, size, location->x, location->y, location->z));
}
void TaskQueueInterface::QueueAddRipple(float size, const NiPoint3* location) {
    ProcessPackedTask(FnvTasks::Make(0x25, size, location->x, location->y, location->z));
}
