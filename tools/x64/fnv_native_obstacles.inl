// Singleton, listeners and task ownership. World/mesh rebuilding is separate.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiPointer.h"
#include "fnv_native_obstacles.h"
#include "fnv_setting_globals.h"
#include "fnv_native_obstacle_batch.h"
#include "ObstacleTaskData.h"
#include "bhkObstacleDeactivationListener.h"
#include "hkpEntityListener.h"
#include "hkpEntityExtendedListeners.h"
#include "bhkRigidBody.h"
#include "ObstacleData.h"
#include "ReferenceObstacleArray.h"
#include "NavMeshInfo.h"
#include "NavMesh.h"
#include "TESObjectREFR.h"
#include <unordered_map>
#include <new>

// 0042fb00 / 0042fd70 / 0042fa40. NavMesh has TESForm and TESChildCell
// before NiRefObject. Always let C++ adjust to that base before refcounting.
namespace {
void SetMesh(NavMesh*& current, NavMesh* next) {
    if (current == next) return;
    if (next) static_cast<NiRefObject*>(next)->IncRefCount();
    auto* previous = current;
    current = next;
    if (previous) static_cast<NiRefObject*>(previous)->DecRefCount();
}
}

NavMeshPtr::NavMeshPtr() : m_pObject(nullptr) {}
NavMeshPtr::NavMeshPtr(RefObject* ptr) : NavMeshPtr() {
    SetMesh(m_pObject, reinterpret_cast<NavMesh*>(ptr));
}
NavMeshPtr::NavMeshPtr(const NavMeshPtr& ptr) : NavMeshPtr() { SetMesh(m_pObject, ptr.m_pObject); }
NavMeshPtr::~NavMeshPtr() { SetMesh(m_pObject, nullptr); }
NavMeshPtr& NavMeshPtr::AssignRetainedObject_0042fdc0(const NavMeshPtr& ptr) {
    SetMesh(m_pObject, ptr.m_pObject);
    return *this;
}
NavMeshPtr& NavMeshPtr::operator=(const NiPointer<NavMesh>& ptr) {
    SetMesh(m_pObject, ptr.m_pObject);
    return *this;
}
NavMesh* NavMeshPtr::operator->() { return m_pObject; }
NavMesh* NavMeshPtr::operator->() const { return m_pObject; }
NavMeshPtr::operator NavMesh*() { return m_pObject; }
NavMeshPtr::operator NavMesh*() const { return m_pObject; }
NavMesh* NavMeshPtr::GetPtr() { return m_pObject; }
NavMesh* NavMeshPtr::GetPtr() const { return m_pObject; }
NavMesh* NavMeshPtr::Modelloader_GetReferencedThis() { return m_pObject; }
NavMesh* NavMeshPtr::AnimatingText_GetFullText() { return m_pObject; }

// 0102f13c: four 004534f0 slots. Shape changes on an entity in a world
// issue removal followed by addition (0062d640), not a fifth empty slot.
hkpEntityActivationListener::~hkpEntityActivationListener() = default;
void hkpEntityListener::EntityAddedCallback(hkpEntity*) {}
void hkpEntityListener::EntityRemovedCallback(hkpEntity*) {}
void hkpEntityListener::entitySetMotionTypeCallback(hkpEntity*) {}
void hkpEntityListener::EntityDeletionCallback(hkpEntity*) {}
void hkpEntityListener::EntityShapeSetCallback(hkpEntity* entity) {
    if (entity && entity->m_world) {
        EntityRemovedCallback(entity);
        EntityAddedCallback(entity);
    }
}

namespace {
bhkRigidBody* Body(hkpEntity* entity) {
    return entity ? reinterpret_cast<bhkRigidBody*>(entity->m_userData) : nullptr;
}
class RemovalListener final : public hkpEntityListener {
    void EntityRemovedCallback(hkpEntity* entity) override {
        if (auto* body = Body(entity)) NavMeshObstacleManager::GetSingleton()->BodyRemoved(body);
    }
};
}

void bhkObstacleDeactivationListener::entityActivatedCallback(hkpEntity* entity) {
    if (auto* body = Body(entity)) NavMeshObstacleManager::GetSingleton()->BodyChanged(body, true);
}
void bhkObstacleDeactivationListener::entityDeactivatedCallback(hkpEntity* entity) {
    if (auto* body = Body(entity)) NavMeshObstacleManager::GetSingleton()->BodyChanged(body, false);
}

struct NavMeshObstacleManager::State {
    FnvObstacleBatch batch;
    std::unordered_map<unsigned, std::unique_ptr<ObstacleTaskData>> pending;
    std::unique_ptr<bhkObstacleDeactivationListener> activation;
    std::unique_ptr<RemovalListener> removal;
    std::mutex events;
    std::vector<bhkRigidBody*> activated, deactivated;
    std::unordered_map<bhkRigidBody*, NiPointer<NiRefObject>> bodies;
    std::vector<ObstacleData*> active; // borrowed from bodies

    void Detach(bhkRigidBody* body) {
        auto* entity = static_cast<hkpEntity*>(body->phkObject);
        if (!entity || !entity->m_extendedListeners) return;
        auto& listeners = *entity->m_extendedListeners;
        int i = listeners.m_activationListeners.indexOf(activation.get());
        if (i >= 0) listeners.m_activationListeners[i] = nullptr;
        i = listeners.m_entityListeners.indexOf(removal.get());
        if (i >= 0) listeners.m_entityListeners[i] = nullptr;
    }
};

NavMeshObstacleManager::NavMeshObstacleManager() : state(new State) {}
NavMeshObstacleManager::~NavMeshObstacleManager() {
    Release();
    delete state;
}

NavMeshObstacleManager* NavMeshObstacleManager::GetSingleton() {
    GetTaskletManager(); // ensure the pool outlives the last group
    static NavMeshObstacleManager instance;
    return &instance;
}

bool NavMeshObstacleManager::Initialize() {
    if (state->activation) return true;
    if (!state->batch.Initialize()) return false;
    std::unique_ptr<bhkObstacleDeactivationListener> activation(new (std::nothrow) bhkObstacleDeactivationListener);
    std::unique_ptr<RemovalListener> removal(new (std::nothrow) RemovalListener);
    if (!activation || !removal) {
        state->batch.Drain(false);
        return false;
    }
    state->activation = std::move(activation);
    state->removal = std::move(removal);
    return true;
}

namespace {
// Havok leaves holes on listener removal. Grow using the same allocator as
// the entity, preserving the two flag bits' borrowed/locked semantics.
template<class T> void Register(hkSmallArray<T*>& list, T* listener) {
    if (list.indexOf(listener) >= 0) return;
    int slot = list.indexOf(nullptr);
    if (slot >= 0) {
        list[slot] = listener;
        return;
    }
    if (list.getSize() == list.getCapacity()) {
        const int cap = list.getCapacity();
        const int limit = list.CAPACITY_MASK;
        if (cap == limit || (list.m_capacityAndFlags & list.LOCKED_FLAG)) throw std::bad_alloc();
        const int next = cap ? (cap * 2 < limit ? cap * 2 : limit) : 1;
        auto* heap = hkMemoryRouter::getInstance().m_heap;
        auto** storage = static_cast<T**>(heap->blockAlloc(next * static_cast<int>(sizeof(T*))));
        if (!storage) throw std::bad_alloc();
        if (cap) std::copy_n(list.m_data, cap, storage);
        if (list.m_data && !(list.m_capacityAndFlags & list.DONT_DEALLOCATE_FLAG))
            heap->blockFree(list.m_data, cap * static_cast<int>(sizeof(T*)));
        list.m_data = storage;
        list.m_capacityAndFlags = static_cast<hkUint16>(next);
    }
    list[list.m_size++] = listener;
}
}

void NavMeshObstacleManager::BodyChanged(bhkRigidBody* body, bool active) {
    std::lock_guard<std::mutex> guard(state->events);
    (active ? state->activated : state->deactivated).push_back(body);
}

void NavMeshObstacleManager::TrackObstacle(ObstacleData* obstacle) {
    auto* body = obstacle->m_pRigidBody.m_pObject;
    if (!body || !state->activation) return;
    auto* entity = static_cast<hkpEntity*>(body->phkObject);
    if (!entity) return;
    entity->getEntityListeners(); // allocates both lists on first use
    auto& lists = *entity->m_extendedListeners;
    Register<hkpEntityActivationListener>(lists.m_activationListeners, state->activation.get());
    try {
        Register<hkpEntityListener>(lists.m_entityListeners, state->removal.get());
        state->bodies[body] = static_cast<NiRefObject*>(obstacle);
    } catch (...) {
        state->Detach(body);
        throw;
    }
}

void NavMeshObstacleManager::BodyRemoved(bhkRigidBody* body) {
    auto it = state->bodies.find(body);
    if (it == state->bodies.end()) return;
    auto* obstacle = static_cast<ObstacleData*>(it->second.operator->());
    if (auto* owner = obstacle->m_pReferenceObstacleArray) {
        auto* ref = static_cast<TESObjectREFR*>(TESForm::GetFormByID(owner->formID));
        if (ref) NavMeshObstacleManager_RemoveObstacleForReference(ref);
    }
}

bool NavMeshObstacleManager::HasPendingTasks() const { return !state->pending.empty(); }

void NavMeshObstacleManager::ProcessDeactivatedObstacles() {
    std::vector<bhkRigidBody*> queued;
    {
        std::lock_guard<std::mutex> guard(state->events);
        queued.swap(state->deactivated);
    }
    for (auto* body : queued) {
        auto it = state->bodies.find(body);
        if (it == state->bodies.end()) continue;
        auto* obstacle = static_cast<ObstacleData*>(it->second.operator->());
        auto& active = state->active;
        active.erase(std::remove(active.begin(), active.end(), obstacle), active.end());
    }
}

void NavMeshObstacleManager::ProcessActivatedObstacles() {
    std::vector<bhkRigidBody*> queued;
    {
        std::lock_guard<std::mutex> guard(state->events);
        queued.swap(state->activated);
    }
    for (auto* body : queued) {
        auto it = state->bodies.find(body);
        if (it == state->bodies.end()) continue;
        auto* obstacle = static_cast<ObstacleData*>(it->second.operator->());
        auto& active = state->active;
        if (std::find(active.begin(), active.end(), obstacle) == active.end())
            active.insert(active.begin(), obstacle);
    }
}

// 006c5ef0 / 006c77a0. One pending task per numeric mesh ID. Operations
// for that mesh accumulate before the whole batch is submitted.
ObstacleTaskData* NavMeshObstacleManager::TaskForMesh(NavMeshInfo* info) {
    auto& slot = state->pending[info->NavMeshID];
    if (!slot) {
        slot.reset(new ObstacleTaskData());
        slot->pInfo = info;
        slot->bPortalModified = false;
    }
    return slot.get();
}

void NavMeshObstacleManager::QueueObstacleTasks() {
    const bool background = *g_011d71a0.Bool();
    auto& pending = state->pending;
    for (auto it = pending.begin(); it != pending.end();) {
        if (state->batch.Submit(it->second.get(), background)) {
            it->second.release();
            it = pending.erase(it);
        } else {
            ++it; // still owned; retry when workers accept jobs again
        }
    }
}

bool NavMeshObstacleManager::ProcessObstacleTask(ObstacleTaskData* task) {
    return state->batch.Submit(task, true);
}
void NavMeshObstacleManager::AddProcessedTask(ObstacleTaskData* task) {
    state->batch.Complete(task);
}
unsigned NavMeshObstacleManager::GetProcessedTaskCount() { return state->batch.Completed(); }
unsigned NavMeshObstacleManager::GetBackgroundTaskCount() { return state->batch.Submitted(); }
bool NavMeshObstacleManager::ClearBackgroundTasks() { return state->batch.Drain(true); }

void NavMeshObstacleManager::ClearAllObstacles() {
    if (state->batch.Submitted()) ClearBackgroundTasks();
    for (auto& entry : state->bodies) {
        state->Detach(entry.first);
        auto* obstacle = static_cast<ObstacleData*>(entry.second.operator->());
        auto& meshes = obstacle->kNavMeshInfos;
        for (unsigned i = 0; i < meshes.count; ++i) {
            NavMeshPtr mesh;
            if (meshes.data[i]->ResolveNavMesh(mesh) && mesh.m_pObject)
                mesh.m_pObject->ClearAllObstacles();
        }
    }
    state->pending.clear();
    state->active.clear();
    state->bodies.clear();
    std::lock_guard<std::mutex> guard(state->events);
    state->activated.clear();
    state->deactivated.clear();
}

void NavMeshObstacleManager::Release() {
    if (!state->activation) return;
    state->batch.Drain(false);
    ClearAllObstacles();
    state->activation.reset();
    state->removal.reset();
}
