#include "fnv_world_tracks.h"

namespace {
using FnvWorld::AgentRecord;
using FnvWorld::AgentSector;

AgentSector& Sector(hkpSimulationIsland& island, int i)
{
    return *reinterpret_cast<AgentSector*>(island.sectors.data[i]);
}

AgentRecord& NextAgent(hkpSimulationIsland& island)
{
    auto& heap = hkMemoryRouter::getInstance().heap();
    auto& list = island.sectors;
    auto& used = island.bytesUsedInLastSector;
    if (used == sizeof(AgentSector)) {
        hkArrayBase<hkpAgentNnSector*> entries;
        entries.m_data = list.data;
        entries.m_iElementCount = list.count;
        entries.m_iCapacityState = int(list.capRaw);
        void* mem = heap.blockAlloc(sizeof(AgentSector));
        if (!mem) throw std::bad_alloc{};
        auto* sector = ::new(mem) AgentSector;
        try {
            entries._pushBack(heap, reinterpret_cast<hkpAgentNnSector*>(sector));
        } catch (...) {
            heap.blockFree(mem, sizeof(AgentSector));
            throw;
        }
        list = {entries.m_data, entries.m_iElementCount, unsigned(entries.m_iCapacityState)};
        used = 0;
    }
    auto& record = Sector(island, list.count - 1).entries[used / sizeof(AgentRecord)];
    used += sizeof(AgentRecord);
    return record;
}

void RemoveAgentAt(hkpSimulationIsland& island, AgentRecord& record)
{
    auto& list = island.sectors;
    auto& used = island.bytesUsedInLastSector;
    auto& last = Sector(island, list.count - 1).entries[used / sizeof(AgentRecord) - 1];
    FnvWorld::RelocateAgent(record, last);
    used -= sizeof(AgentRecord);
    if (!used) {
        hkMemoryRouter::getInstance().heap().blockFree(list.data[--list.count], sizeof(AgentSector));
        used = sizeof(AgentSector);
    }
}

hkpSimulationIsland& AgentDestination(const AgentRecord& record)
{
    for (auto* collidable : record.header.m_collidable) {
        auto* body = reinterpret_cast<hkpEntity*>(reinterpret_cast<char*>(collidable) + collidable->m_ownerOffset);
        auto* island = body->m_simulationIsland;
        if (island && island->storageIndex != 0xffff) return *island;
    }
    throw std::logic_error("contact without a movable island");
}
}

// Moving only the changed entries preserves the order of the sparse case.
// Otherwise detach all sectors first: the old island may be a destination.
void SplitIslandAgents(hkpSimulationIsland& island, bool sparse)
{
    auto& list = island.sectors;
    auto& used = island.bytesUsedInLastSector;
    if (!list.count) return;
    const int count = (list.count - 1) * 4 + int(used / sizeof(AgentRecord));
    if (sparse) {
        for (int i = 0, remaining = count; remaining; --remaining) {
            auto& record = Sector(island, i / 4).entries[i % 4];
            auto& dest = AgentDestination(record);
            if (&dest == &island) { ++i; continue; }
            FnvWorld::RelocateAgent(NextAgent(dest), record);
            RemoveAgentAt(island, record);
        }
        return;
    }

    auto old = list;
    auto* first = old.data[0];
    if (old.data == &island.inlineSector) old.data = &first;
    list = {&island.inlineSector, 0, 0x80000001u};
    used = sizeof(AgentSector);
    auto& heap = hkMemoryRouter::getInstance().heap();
    for (int i = 0; i < count; ++i) {
        auto& entry = reinterpret_cast<AgentSector*>(old.data[i / 4])->entries[i % 4];
        FnvWorld::RelocateAgent(NextAgent(AgentDestination(entry)), entry);
    }
    for (int i = 0; i < old.count; ++i)
        heap.blockFree(old.data[i], sizeof(AgentSector));
    if (!(old.capRaw & 0x80000000u))
        heap.bufFree(old.data, int((old.capRaw & 0x3fffffffu) * sizeof(*old.data)));
}
