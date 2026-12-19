void hkpWorld::hkpWorld_addWorldDeletionListener(void* listener)
{
    m_worldDeletionListeners.pushBack(listener);
}

void hkpWorld::hkpWorld_addWorldPostSimulationListener(void* listener)
{
    m_worldPostSimulationListeners.pushBack(listener);
}

// 00d0b530: callbacks can remove themselves during reverse traversal;
// the dispatcher compacts the null slots when it returns.
void bpb::hkpBroadPhaseBorder::WorldDeletedCallback(hkpWorld* world)
{
    if (!world || m_pOwningWorld != world) return;
    for (void*& listener : world->m_worldDeletionListeners)
        if (listener == static_cast<hkpWorldDeletionListener*>(this)) listener = nullptr;
    for (void*& listener : world->m_worldPostSimulationListeners)
        if (listener == static_cast<hkpWorldPostSimulationListener*>(this)) listener = nullptr;
    m_pOwningWorld = nullptr;
    removeReference();
}

void bpb::hkpBroadPhaseBorder::maxPositionExceededCallback(hkpEntity* entity)
{
    if (m_type == 0 || m_type == 1)
        static_cast<hkpRigidBody*>(entity)->hkpRigidBody_setMotionType(5, 1, 0);
    else if (m_type == 2 && m_pOwningWorld && entity->m_world == m_pOwningWorld)
        m_pOwningWorld->removeEntity(entity);
}

void bpb::hkpBroadPhaseBorder::postSimulationCallback(hkpWorld*)
{
    auto& queue = m_kPostponedCallbacks;
    if (queue.getSize() > 1)
        std::sort(queue.begin(), queue.end(), [](void* a, void* b) {
            return static_cast<hkpEntity*>(a)->m_uid < static_cast<hkpEntity*>(b)->m_uid;
        });
    for (int i = 0; i < queue.getSize(); ++i)
        maxPositionExceededCallback(static_cast<hkpEntity*>(queue[i]));
    for (int i = 0; i < queue.getSize(); ++i)
        static_cast<hkpEntity*>(queue[i])->hkReferencedObject::removeReference();
    queue.m_iElementCount = 0;
}

bpb::hkpBroadPhaseBorder::~hkpBroadPhaseBorder()
{
    for (auto* phantom : m_kPhantoms)
        if (phantom) phantom->hkReferencedObject::removeReference();
    for (int i = 0; i < m_kPostponedCallbacks.getSize(); ++i)
        static_cast<hkpEntity*>(m_kPostponedCallbacks[i])->hkReferencedObject::removeReference();
}
