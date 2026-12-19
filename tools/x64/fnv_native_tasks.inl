// PC 0086c620, 00877be0, 00877cc0, 0087a7d0: the queue is a FIFO
// with a count of open producers, not a semaphore counting pending jobs.
#include "fnv_native_task_interface.h"
#include "fnv_native_allocator.h"
#include <windows.h>
#include <new>

TaskQueueInterface* DAT_011df1a8 = nullptr;
static std::atomic<bool> queueActive{true};

namespace FnvTasks {
struct Queue::Node {
    Node* next;
    BSPackedTask task;
};
struct Queue::Page {
    Page* previous;
    Node nodes[(65536 - sizeof(Page*)) / sizeof(Node)];
};
struct Queue::Lock {
    volatile long& word;
    explicit Lock(volatile long& target) : word(target) {
        while (InterlockedCompareExchange(&word, 1, 0))
            SwitchToThread();
    }
    ~Lock() { InterlockedExchange(&word, 0); }
};

Queue::Storage::~Storage() {
    while (pages) {
        auto* page = pages;
        pages = page->previous;
        page->~Page();
        FnvMemory::Free(page);
    }
}

Queue::Queue(Storage& storage, Callback callback)
    : pool(storage), inputs(0, 100), dispatch(callback) {}

bool Queue::Push(const BSPackedTask& task) {
    Lock guard(lock);
    Node* node = pool.recycled;
    if (node) {
        pool.recycled = node->next;
    } else {
        if (pool.next == pool.limit) {
            void* raw = FnvMemory::Allocate(sizeof(Page), alignof(Page));
            if (!raw)
                return false;
            auto* page = new (raw) Page;
            page->previous = pool.pages;
            pool.pages = page;
            pool.next = page->nodes;
            pool.limit = pool.next + (sizeof(page->nodes) / sizeof(Node));
        }
        node = pool.next++;
    }
    node->task = task;
    node->next = nullptr;
    *tail = node;
    tail = &node->next;
    return true;
}

bool Queue::HasPendingWork() {
    Lock guard(lock);
    return head && !processing;
}

void Queue::Process() {
    for (;;) {
        BSPackedTask task;
        bool ready = false;
        {
            Lock guard(lock);
            processing = true;
            if (Node* node = head) {
                head = node->next;
                if (!head)
                    tail = &head;
                task = node->task;
                node->next = pool.recycled;
                pool.recycled = node;
                ready = true;
            } else if (!InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(&inputs.iCount), 0, 0)) {
                processing = false;
                return;
            }
        }
        // Dispatch can queue further work. Never hold the queue lock here.
        if (ready)
            dispatch(task);
        else
            SwitchToThread();
    }
}

MainQueues::MainQueues() : primary(primaryPool, TaskQueueInterface::TaskUnpackFunc),
                           secondary(secondaryPool, TaskQueueInterface::TaskUnpackFunc) {}
MainQueues::~MainQueues() { Stop(); }

void MainQueues::Start() {
    if (DAT_011df1a8)
        return;
    auto* binding = new TaskQueueInterface(primary, secondary);
    primary.BeginInput();
    secondary.BeginInput();
    queueActive = true;
    DAT_011df1a8 = binding;
}

void MainQueues::Stop() {
    auto* binding = DAT_011df1a8;
    if (!binding || binding->m_pPrimaryTaskProcessor != &primary)
        return;
    primary.EndInput();
    secondary.EndInput();
    DAT_011df1a8 = nullptr;
    delete binding;
}

void BeginInput() {
    if (auto* q = DAT_011df1a8)
        q->m_pPrimaryTaskProcessor->BeginInput();
}
void EndInput() {
    if (auto* q = DAT_011df1a8)
        q->m_pPrimaryTaskProcessor->EndInput();
}
void BeginSecondaryInput() {
    if (auto* q = DAT_011df1a8)
        q->m_pSecondaryTaskProcessor->BeginInput();
}
void EndSecondaryInput() {
    if (auto* q = DAT_011df1a8)
        q->m_pSecondaryTaskProcessor->EndInput();
}
void ProcessPrimary() {
    if (auto* q = DAT_011df1a8) {
        q->m_pTaskQueueProcessor = q->m_pSecondaryTaskProcessor;
        q->m_uiTaskFlags = GetCurrentThreadId();
        q->m_pPrimaryTaskProcessor->Process();
        q->m_uiTaskFlags = 0;
    }
}
void ProcessSecondary() {
    if (auto* q = DAT_011df1a8)
        q->ProcessTaskQueue();
}
bool ShouldQueueMore() {
    auto* q = DAT_011df1a8;
    return q && q->m_pPrimaryTaskProcessor->HasPendingWork();
}
unsigned long ProcessingThread() {
    auto* q = DAT_011df1a8;
    return q ? q->m_uiTaskFlags.load() : 0;
}
void SetActive(bool active) { queueActive = active; }
}

TaskQueueInterface* TaskQueueInterface::GetInstance() { return DAT_011df1a8; }

void TaskQueueInterface::ProcessTaskQueue() {
    m_uiTaskFlags = GetCurrentThreadId();
    m_pSecondaryTaskProcessor->Process();
    m_uiTaskFlags = 0;
    m_pTaskQueueProcessor = m_pPrimaryTaskProcessor;
}

void TaskQueueInterface::ProcessPackedTask(const BSPackedTask& task) {
    if (!queueActive)
        TaskUnpackFunc(task);
    else if (!m_pTaskQueueProcessor.load()->Push(task))
        DebugBreak();
}

// Producers that only transfer values do not depend on the scene or game classes.
void TaskQueueInterface::QueueActorMoveCharController(Actor* actor) {
    if (actor)
        ProcessPackedTask(FnvTasks::Make(0x2c, actor));
}
void TaskQueueInterface::QueueHavokMove(TESObjectREFR* ref) {
    ProcessPackedTask(FnvTasks::Make(0x29, ref));
}
void TaskQueueInterface::QueueSet3DNull(TESObjectREFR* ref) {
    ProcessPackedTask(FnvTasks::Make(0x17, ref));
}
void TaskQueueInterface::QueueWeaponFire(TESObjectWEAP* weapon, TESObjectREFR* ref) {
    ProcessPackedTask(FnvTasks::Make(0x20, weapon, ref));
}
void TaskQueueInterface::QueueParallelTaskProcessing() {
    ProcessPackedTask(FnvTasks::Make(0x04));
}
void TaskQueueInterface::QueueUpdateDestructibleObject(TESObjectREFR* ref, float damage, bool self) {
    if (ref)
        ProcessPackedTask(FnvTasks::Make(0x0d, ref, damage, self));
}
void TaskQueueInterface::QueueActorKill(Actor* actor, float* damage, DismemberLimbTaskData* data) {
    if (actor)
        ProcessPackedTask(FnvTasks::Make(0x0e, actor, damage, data));
}
void TaskQueueInterface::QueueActorMeleeAttack(Actor* actor, bool power, bool combat) {
    if (actor)
        ProcessPackedTask(FnvTasks::Make(0x0f, actor, power, combat));
}
void TaskQueueInterface::QueueActorKnockExplosion(Actor* actor, float x, float y, float z, float magnitude) {
    if (actor)
        ProcessPackedTask(FnvTasks::Make(0x10, actor, x, y, z, magnitude));
}
void TaskQueueInterface::QueueHavokInit(TESObjectREFR* ref) {
    ProcessPackedTask(FnvTasks::Make(0x2d, ref));
}
void TaskQueueInterface::QueueDismemberLimb(Actor* actor, int location, int limb, bool explode, bool spray) {
    ProcessPackedTask(FnvTasks::Make(0x18, actor, location, limb, explode, spray));
}
void TaskQueueInterface::QueueWaterObjectForAdd(TESObjectREFR* water, TESObjectREFR* object, float height) {
    ProcessPackedTask(FnvTasks::Make(0x19, water, object, height));
}
void TaskQueueInterface::QueueWaterObjectForRemove(TESObjectREFR* water, TESObjectREFR* object, float height) {
    ProcessPackedTask(FnvTasks::Make(0x1a, water, object, height));
}
void TaskQueueInterface::QueueObstacleDoorOpen(TESObjectREFR* door) {
    ProcessPackedTask(FnvTasks::Make(0x1b, door));
}
void TaskQueueInterface::QueueObstacleDoorClose(TESObjectREFR* door) {
    ProcessPackedTask(FnvTasks::Make(0x1c, door));
}
void TaskQueueInterface::QueueCharacterReset3D(Character* actor) {
    ProcessPackedTask(FnvTasks::Make(0x1d, actor));
}
void TaskQueueInterface::QueueSetOpenState(TESObjectREFR* ref, bool open, bool snap) {
    ProcessPackedTask(FnvTasks::Make(0x1e, ref, open, snap));
}
void TaskQueueInterface::QueueActorSetHavokWeapon(Actor* actor, bool constrain) {
    ProcessPackedTask(FnvTasks::Make(0x23, actor, constrain));
}
void TaskQueueInterface::QueueActorTriggerPain(Actor* actor, bool voice, bool blur) {
    ProcessPackedTask(FnvTasks::Make(0x26, actor, voice, blur));
}
void TaskQueueInterface::QueueActorApplyCriticalStage(Actor* actor) {
    ProcessPackedTask(FnvTasks::Make(0x27, actor));
}
void TaskQueueInterface::QueueActorResetLoadedAnims(Actor* actor) {
    ProcessPackedTask(FnvTasks::Make(0x28, actor));
}
void TaskQueueInterface::QueueDeleteActiveEffect(ActiveEffect* effect) {
    ProcessPackedTask(FnvTasks::Make(0x2e, effect));
}
void TaskQueueInterface::QueuePickedUpObjectRemoval(TESObjectREFR* ref, bool remove) {
    if (ref)
        ProcessPackedTask(FnvTasks::Make(0x30, ref, remove));
}
