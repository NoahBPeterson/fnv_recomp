#pragma once
#include "BSSimpleArray.h"
#include "CombatTarget.h"
#include "fnv_combat_strategy_api.h"
#include <cstddef>
#include <cstring>

class Actor;

namespace FnvCombat {
// PC 00985d10 constructs these arrays at +8 and +18; 00903600 reads
// the first pointer of each five-field record. This is a non-owning view
// of a group, never the allocation size of the whole group.
struct MemberEntry {
    Actor* actor;
    int assignment;
    float damagePerSecond, strength;
    void* cluster;
};
struct StrategyTimer {
    float started, interval;
    bool Ready(float now) const { return now - started > interval; }
    void Start(float now, float delay) { started = now; interval = delay; }
};
struct GroupPrefix {
    unsigned slot, id;
    BSSimpleArray<CombatTarget> targets;
    BSSimpleArray<MemberEntry> members;
    CombatGroupStrategy* strategy;
    bool forced;
    StrategyTimer select, validate;
    unsigned lastStrategy;
    float lastChosen;
    void ResetAssignments()
    {
        for (unsigned i = 0; i < members.iSize; ++i)
            members.pBuffer[i].assignment = 0;
    }
};
// Only use this on live targets. During loading the same bytes hold a form ID.
inline Actor* TargetActor(const CombatTarget& target)
{
    Actor* actor;
    std::memcpy(&actor, target.pActor, sizeof(actor));
    return actor;
}

static_assert(sizeof(CombatTarget) == 0x68, "combat target stride");
static_assert(offsetof(GroupPrefix, targets) == 8, "target list");
static_assert(sizeof(MemberEntry) == (sizeof(void*) == 4 ? 20 : 32), "combat member");
static_assert(offsetof(GroupPrefix, members) == (sizeof(void*) == 4 ? 24 : 32), "member list");
static_assert(offsetof(GroupPrefix, strategy) == (sizeof(void*) == 4 ? 40 : 56), "strategy");
static_assert(offsetof(GroupPrefix, lastChosen) == (sizeof(void*) == 4 ? 68 : 88), "selection timestamp");
}
