// PC bhkWorld batch entry points. This is included by hkpworld.cpp, which
// supplies the allocator-aware hkArray bodies used by GetEntities.
#include "hkpConstraintInstance.h"
#include "bhkPhantom.h"
#include "NiUpdateData.h"
#include "NiCollisionObject.h"
#include "bhkNiCollisionObject.h"
#include "fnv_collision_lookup.h"

// Initial data in the PC image. TES sets the removal rate independently of
// the addition budget. Main clears 012677a2 at the start of each frame.
bool DAT_011afe58 = true;
unsigned char DAT_011afe59 = 1;
int DAT_011afe5c = 3;
float DAT_011afe60 = 1.0f;
float DAT_011afe64 = 0.016f, DAT_011afe68 = 0.016f;
float DAT_011afe6c = 0.032f, DAT_011afe70 = 0.05f;
unsigned DAT_011afe7c = 100, DAT_011afe80 = 100;
char DAT_012677a0 = 0, DAT_012677a1 = 0;
unsigned char DAT_012677a2 = 0, DAT_012677a3 = 0;
float DAT_012677ac = 0, DAT_012677b0 = 0;
unsigned DAT_012677b4 = 0, DAT_012677b8 = 0;
float DAT_012677bc = 0, DAT_012677c0 = 0, DAT_012677c4 = 0;
int DAT_012677c8 = 0;
char DAT_012677cd = 0;
extern unsigned char DAT_01267b44;

void* bhkWorld::v37() { return phkObject; } // 00d47a30
void bhkWorld::bhkWorld_StartBatchingAdds() { ++iBatchAdd; }
void bhkWorld::bhkWorld_StartBatchingRemovals() { ++iBatchRemove; }

void bhkWorld::bhkWorld_StopBatchingAdds(bool partial)
{
    FnvPhysics::StopAdds(iBatchAdd, adds, partial, DAT_011afe80, DAT_012677a2,
        [this](hkpEntity** entries, unsigned n) { bhkWorld_AddEntities(entries, n); },
        [this] {
            AddBatchedPhantoms();
            bhkWorld_AddBatchedActions();
            AddBatchedConstraints();
        });
}

namespace {
bhkWorldObject* BatchOwner(hkpEntity& entity)
{
    // The collidable belongs to the entity itself. The original recovers
    // the containing object via its signed offset, then reads userData.
    if (entity.m_kCollidable.m_broadPhaseHandle.m_type != 1)
        return nullptr;
    return reinterpret_cast<bhkWorldObject*>(entity.m_userData);
}

void UpdateBatchCollision(hkpPhantom& phantom)
{
    if (auto* object = FnvCollision::Lookup<NiCollisionObject>(
            phantom.m_properties, &bhkNiCollisionObject::ms_RTTI))
    {
        NiUpdateData update(0.0f, false, false);
        object->Unk_24(update);
    }
}
}

void __cdecl PropagateStateToChildren(hkpWorld*, hkpSimulationIsland*);

// PC 00c674d0. Split only the first eligible island after submitting the
// batch, and only wake up bodies whose velocities exceed the tolerance.
void bhkWorld::bhkWorld_AddEntities(hkpEntity** entries, unsigned count) throw()
{
    AutoMemContext context(16);
    auto* world = GetHkpWorld();
    if (!world)
        return;
    world->addEntityBatch(entries, static_cast<int>(count), 0);
    bool split = false;
    for (unsigned i = 0; i < count; ++i)
    {
        auto* entity = entries[i];
        auto* body = BatchOwner(*entity);
        if (body)
            body->iFlags &= ~0x10u;
        else
            world->removeEntity(entity);
        auto* island = entity->m_simulationIsland;
        if (!split && island && island->storageIndex != 0xffff)
        {
            if (DAT_01267b44)
                world->findInitialContactPoints(island->entities.data, island->entities.count);
            PropagateStateToChildren(world, island);
            split = true;
        }
        auto* native = body ? static_cast<hkpEntity*>(body->phkObject) : nullptr;
        if (native && (FnvPhysics::Moving(native->m_motion.m_kTranslationalVelocity.elements) ||
                       FnvPhysics::Moving(native->m_motion.m_kAngularVelocity.elements)))
            native->activate_00c9c1d0();
        entity->hkReferencedObject::removeReference();
        entries[i] = nullptr;
    }
}

void bhkWorld::DrainEntities(bool partial)
{
    AutoMemContext context(16);
    removals.Clamp();
    auto* world = removals.count ? GetHkpWorld() : nullptr;
    if (!world)
        return;
    const unsigned first = partial && removals.count > DAT_011afe7c ?
        removals.count - DAT_011afe7c : 0;
    world->removeEntityBatch(removals.entries + first, static_cast<int>(removals.count - first));
    for (unsigned i = first; i < removals.count; ++i)
    {
        auto* entity = removals.entries[i];
        if (auto* body = BatchOwner(*entity))
            body->iFlags &= ~0x20u;
        entity->hkReferencedObject::removeReference();
        removals.entries[i] = nullptr;
    }
    removals.count = first;
}

void bhkWorld::FlushEntries() throw() { DrainEntities(true); }
void bhkWorld::RemoveBatchedEntities() { DrainEntities(false); }

void bhkWorld::AddBatchedPhantoms()
{
    AutoMemContext context(16);
    phantoms.Clamp();
    if (auto* world = phantoms.count ? GetHkpWorld() : nullptr)
    {
        world->addPhantomBatch(phantoms.entries, static_cast<int>(phantoms.count));
        phantoms.Consume([world](hkpPhantom* phantom) {
            if (auto* owner = reinterpret_cast<bhkPhantom*>(phantom->m_userData))
                owner->batchFlags &= 0xef;
            else
                world->removePhantom(phantom);
            UpdateBatchCollision(*phantom);
        });
    }
}

void bhkWorld::ClearReferences()
{
    AutoMemContext context(16);
    phantoms.Clamp();
    if (auto* world = phantoms.count ? GetHkpWorld() : nullptr)
    {
        world->removePhantomBatch(phantoms.entries, static_cast<int>(phantoms.count));
        phantoms.Consume([](hkpPhantom* phantom) {
            if (auto* owner = reinterpret_cast<bhkPhantom*>(phantom->m_userData))
                owner->batchFlags &= 0xdf;
        });
    }
}

void bhkWorld::bhkWorld_AddBatchedActions() throw()
{
    AutoMemContext context(16);
    if (auto* world = actions.count ? GetHkpWorld() : nullptr)
        actions.Consume([world](hkpAction* action) {
            if (action->m_world)
                return;
            hkArray<hkpEntity*> participants;
            action->GetEntities(participants);
            for (int i = 0; i < participants.m_iElementCount; ++i)
                if (!participants.m_data[i] || participants.m_data[i]->m_world != world)
                    return;
            world->addAction(action);
        });
}

void bhkWorld::ReleaseBodies()
{
    AutoMemContext context(16);
    if (auto* world = actions.count ? GetHkpWorld() : nullptr)
        actions.Consume([world](hkpAction* action) {
            if (action->m_world)
                world->removeAction(action);
        });
}

void bhkWorld::AddBatchedConstraints() throw()
{
    AutoMemContext context(16);
    if (auto* world = constraints.count && !adds.count ? GetHkpWorld() : nullptr)
        constraints.Consume([world](hkpConstraintInstance* item) {
            if (FnvPhysics::Ready(*item))
                world->addConstraint(item);
        });
}

void bhkWorld::ProcessPendingItems()
{
    AutoMemContext context(16);
    if (auto* world = constraints.count ? GetHkpWorld() : nullptr)
        constraints.Consume([world](hkpConstraintInstance* item) {
            if (item->m_owner)
                world->removeConstraint(item);
        });
}

// 00c6b320: a full constraint queue must flush its prerequisite queues
// before retaining another constraint. This does not end the outer batch.
void bhkWorld::AddConstraint(hkpConstraintInstance* item)
{
    auto* world = GetHkpWorld();
    if (!item || !world)
        return;
    if (!iBatchAdd)
    {
        if (FnvPhysics::Ready(*item))
            world->addConstraint(item);
        return;
    }
    if (constraints.count >= FnvPhysics::Constraints)
    {
        FnvPhysics::Flush(adds, false, DAT_011afe80, DAT_012677a2,
            [this](hkpEntity** entries, unsigned n) { bhkWorld_AddEntities(entries, n); });
        AddBatchedPhantoms();
        bhkWorld_AddBatchedActions();
        AddBatchedConstraints();
    }
    if (constraints.count < FnvPhysics::Constraints)
    {
        item->addReference();
        constraints.entries[constraints.count++] = item;
    }
}

