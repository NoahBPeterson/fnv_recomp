// 00c90ed0: only the two high bits of each inactive-frame counter change.
void hkpMotion::SetFlagBits(unsigned a, unsigned b, int code)
{
    if ((code & 3) < (m_deactivationIntegrateCounter & 3)) a = ~a;
    if (code < m_deactivationIntegrateCounter) b = ~b;
    auto& counts = m_deactivationNumInactiveFrames;
    counts[0] = static_cast<unsigned short>((counts[0] & 0x3fff) | (a << 14));
    counts[1] = static_cast<unsigned short>((counts[1] & 0x3fff) | (b << 14));
}

void hkpMotion::SetFlagBits(int a, int b, int code)
{
    SetFlagBits(unsigned(a), unsigned(b), code);
}

hkMotionState* hkpRigidBody::GetMotionState() { return &m_motion.m_kMotionState; }

// 00cb4640 and 00cb3d10. Fixed bodies always use the fixed island.
// For active bodies the sparse-island search is limited to the last 20.
void hkpWorldOperationUtil_addEntitySI(hkpWorld* world, hkpEntity* body, int activation)
{
    auto* island = static_cast<hkpSimulationIsland*>(world->m_fixedIsland);
    const bool fixed = static_cast<hkpMotion::MotionType>(body->m_motion.m_type) == 5;
    if (!fixed && !world->m_wantSimulationIslands)
        island = static_cast<hkpSimulationIsland*>(world->m_activeSimulationIslands[0]);
    else if (!fixed) {
        const bool active = activation == 1;
        auto& list = world->m_activeSimulationIslands;
        island = nullptr;
        if (active && world->m_minDesiredIslandSize > 4) {
            for (int i = list.getSize() - 1; i >= 0 && i >= list.getSize() - 20; --i) {
                auto* other = static_cast<hkpSimulationIsland*>(list[i]);
                const auto size = (std::max)(other->entities.count, other->unk1C);
                if ((other->flags26 & 12) && unsigned(size) + 4 < world->m_minDesiredIslandSize) {
                    other->flags25 = (other->flags25 & ~8) | 4;
                    island = other;
                    break;
                }
            }
        }
        if (!island) island = AppendIsland(*world, active);
    }
    island->hkpSimulationIsland_internalAddEntity(body);
    body->m_world = world;
    if (!fixed && island->entities.count == 1) island->unk24 = static_cast<unsigned char>(body->m_uid);
}

void hkpSimulationIsland::RemoveItem(hkpEntity* body)
{
    auto* moved = entities.data[--entities.count];
    entities.data[body->m_storageIndex] = moved;
    moved->m_storageIndex = body->m_storageIndex;
    body->m_simulationIsland = nullptr;
    body->m_storageIndex = 0xffff;
    flags25 = (flags25 & ~2) | 1;
}

void hkpWorldOperationUtil_removeEntitySI(hkpWorld* world, hkpEntity* body)
{
    auto* island = body->m_simulationIsland;
    body->m_world = nullptr;
    island->RemoveItem(body);
    if (island->storageIndex == 0xffff || island->entities.count || !world->m_wantSimulationIslands)
        return;
    auto& list = (island->flags26 & 3) ? world->m_activeSimulationIslands : world->m_inactiveSimulationIslands;
    auto* moved = static_cast<hkpSimulationIsland*>(list.back());
    list[island->storageIndex] = moved;
    moved->storageIndex = island->storageIndex;
    --list.m_iElementCount;
    ClearSlotReference(world, island);
    delete island;
}

void hkpWorldOperationUtil_addEntityBP(hkpWorld*, hkpEntity*);
void hkpWorldOperationUtil_removeEntityBP(hkpWorld*, hkpEntity*);
void hkpWorldCallbackUtil_fireEntityAdded(hkpWorld*, hkpEntity*);
void hkpWorldCallbackUtil_fireEntityRemoved(hkpWorld*, hkpEntity*);
void hkpEntityCallbackUtil_fireEntityAdded(hkpEntity*);
void hkpEntityCallbackUtil_fireEntityRemoved(hkpEntity*);
void hkpEntity_updateBoundingVolume(hkpEntity*, hkpWorld*, const hkpShape*);
void hkpCollidable_freeBoundingVolumeData(hkpCollidableBoundingVolumeData&);

namespace {
struct EntityOperation
{
    unsigned char type;
    hkpEntity* body;
    int activation;
};
}

void* hkpWorld::hkpWorld_addEntity(hkpRigidBody* body, int activation)
{
    return addEntity(body, activation);
}

hkpEntity* hkpWorld::addEntity(hkpEntity* body, int activation)
{
    if (m_criticalOperationsLockCount) {
        EntityOperation op{1, body, activation};
        hkpWorld_queueOperation(&op);
        return nullptr;
    }
    auto& collidable = body->m_kCollidable;
    auto& motion = body->m_motion;
    hkpEntity_updateBoundingVolume(body, this, collidable.m_pCollisionShape);
    if (!collidable.m_pMotionState) collidable.m_pMotionState = &motion.m_kMotionState;
    auto& swept = motion.m_kMotionState.m_kSweptTransform;
    swept.m_centerOfMass0.w = swept.m_vCenterOfMass1.w = 0.f;
    motion.m_deactivationNumInactiveFrames[0] = motion.m_deactivationNumInactiveFrames[1] = 0;
    m_criticalOperationsAllowed = false;
    body->m_uid = ++m_lastEntityUid;
    hkpWorldOperationUtil_addEntitySI(this, body, activation);
    body->addReference();
    motion.SetFlagBits(int(solver.inactive0), int(solver.inactive1), int(solver.integrateCounter));
    ++m_criticalOperationsLockCount;
    m_criticalOperationsAllowed = true;
    if (collidable.m_pCollisionShape) hkpWorldOperationUtil_addEntityBP(this, body);
    hkpWorldCallbackUtil_fireEntityAdded(this, body);
    hkpEntityCallbackUtil_fireEntityAdded(body);
    unlockAndAttemptToExecutePendingOperations();
    return body;
}

hkBool hkpWorld::removeEntity(hkpEntity* body)
{
    if (m_criticalOperationsLockCount) {
        EntityOperation op{2, body, 0};
        hkpWorld_queueOperation(&op);
        return false;
    }
    ++m_criticalOperationsLockCount;
    if (body->m_kCollidable.m_pCollisionShape) hkpWorldOperationUtil_removeEntityBP(this, body);
    hkpWorldCallbackUtil_fireEntityRemoved(this, body);
    hkpEntityCallbackUtil_fireEntityRemoved(body);
    m_criticalOperationsAllowed = false;
    hkpWorldOperationUtil_removeEntitySI(this, body);
    auto& bounds = body->m_kCollidable.m_boundingVolumeData;
    if (bounds.m_pChildShapeAabbs) hkpCollidable_freeBoundingVolumeData(bounds);
    if (!body->m_memSizeAndFlags) body->vf05();
    body->hkReferencedObject::removeReference();
    m_criticalOperationsAllowed = true;
    unlockAndAttemptToExecutePendingOperations();
    return true;
}
