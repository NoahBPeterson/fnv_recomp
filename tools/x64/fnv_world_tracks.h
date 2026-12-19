#pragma once

#include <cstring>
#include <stdexcept>
#include "hkpAgentNnEntry.h"
#include "hkpLinkedCollidable.h"

namespace FnvWorld {
// 00cfeca0 copies 128 bytes and 00cfe020 releases an empty 512-byte
// sector. These are storage units, not counts of pointers.
struct alignas(16) AgentRecord
{
    hkpAgentNnEntry header;
    unsigned char data[128 - sizeof(hkpAgentNnEntry)];
};
static_assert(sizeof(AgentRecord) == 128);
static_assert(offsetof(hkpAgentNnEntry, m_collidable) == (sizeof(void*) == 4 ? 16 : 24));

struct AgentSector { AgentRecord entries[4]; };
static_assert(sizeof(AgentSector) == 512);

inline void RelocateAgent(AgentRecord& to, const AgentRecord& from)
{
    if (&to == &from) return;
    hkpLinkedCollidable::CollisionKeyEntry* keys[2];
    for (unsigned i = 0; i < 2; ++i) {
        auto* collidable = from.header.m_collidable[i];
        const auto slot = from.header.m_agentIndexOnCollidable[i];
        if (!collidable || slot >= collidable->m_collisionEntries.m_iElementCount)
            throw std::out_of_range("invalid collision entry index");
        keys[i] = reinterpret_cast<hkpLinkedCollidable::CollisionKeyEntry*>(
            collidable->m_collisionEntries.m_data) + slot;
    }
    to = from;
    for (auto* key : keys)
        key->m_pAgentEntry = reinterpret_cast<NarrowPhaseAgentEntry*>(&to.header);
}
}
