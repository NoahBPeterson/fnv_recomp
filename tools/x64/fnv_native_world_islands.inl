// Native island storage. The first entity and sector live in the island;
// only buffers grown past that capacity belong to the Havok heap.
static_assert(sizeof(hkpConstraintOwner) == sizeof(hkReferencedObject) + 4 * sizeof(int));
static_assert(offsetof(hkpSimulationIsland, m_pOwningWorld) == sizeof(hkpConstraintOwner));
static_assert(offsetof(hkpSimulationIsland, entities) == (sizeof(void*) == 4 ? 0x48 : 0x60));
static_assert(sizeof(hkpSimulationIsland) == (sizeof(void*) == 4 ? 0x6c : 0x98));

hkpSimulationIsland::hkpSimulationIsland(hkpWorld* world)
    : m_pOwningWorld(world),
      unk1C(0), storageIndex(0xffff), dirtyIndex(0xffff), unk24(0), flags25(0), flags26(5),
      unk27(0), m_fIslandValueBeforeActions1(0.f), m_fIslandValueBeforeActions2(0.f),
      actions{nullptr, 0, 0x80000000u}, m_fIslandValueBeforeEntities(-10.f),
      entities{&inlineEntity, 0, 0x80000001u}, inlineEntity(nullptr), bytesUsedInLastSector(0x200),
      sectors{&inlineSector, 0, 0x80000001u}, inlineSector(nullptr)
{
    m_iMaxSchemaSize = m_iSchemaByteSize = m_iSolverResultCount = m_iSolverElementTemporaryCount = 0;
    m_kMultiThreadCheck.m_markBitStack = 0;
}

hkpSimulationIsland::~hkpSimulationIsland() throw()
{
    auto release = [](auto& list) {
        if (!(list.capRaw & 0x80000000u))
            hkMemoryRouter::getInstance().heap().bufFree(list.data,
                int((list.capRaw & 0x3fffffffu) * sizeof(*list.data)));
    };
    release(sectors);
    release(entities);
    release(actions);
}

void hkpSimulationIsland::hkpSimulationIsland_internalAddEntity(hkpEntity* entity)
{
    if (entities.count >= 0xffff)
        throw std::length_error("island entity index exhausted");
    hkArrayBase<hkpEntity*> storage;
    storage.m_data = entities.data;
    storage.m_iElementCount = entities.count;
    storage.m_iCapacityState = int(entities.capRaw);
    storage._pushBack(hkMemoryRouter::getInstance().heap(), entity);
    entity->m_simulationIsland = this;
    entity->m_storageIndex = static_cast<unsigned short>(entities.count);
    entities = {storage.m_data, storage.m_iElementCount, unsigned(storage.m_iCapacityState)};
}

// 00cb4000 and 00c93e50 both remove the dirty-list entry before freeing an island.
void ClearSlotReference(hkpWorld* world, hkpSimulationIsland* island)
{
    if (island->dirtyIndex == 0xffff) return;
    world->m_dirtySimulationIslands[island->dirtyIndex] = nullptr;
    island->dirtyIndex = 0xffff;
}

namespace {
hkpSimulationIsland* AppendIsland(hkpWorld& world, bool active)
{
    auto& list = active ? world.m_activeSimulationIslands : world.m_inactiveSimulationIslands;
    if (list.getSize() >= 0xffff)
        throw std::length_error("simulation island index exhausted");
    auto* island = FnvHavok::Own(new hkpSimulationIsland(&world));
    island->flags26 = active ? 5 : 0;
    island->storageIndex = static_cast<unsigned short>(list.getSize());
    island->unk24 = static_cast<unsigned char>(island->storageIndex);
    try {
        list.pushBack(island);
    } catch (...) {
        delete island;
        throw;
    }
    return island;
}
}
