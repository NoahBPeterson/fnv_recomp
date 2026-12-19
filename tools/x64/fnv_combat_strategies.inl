// 0098fdd0..00990ec0: one owner for the four native strategy objects.
// Group is always the first argument, evaluation scratch the second.
#include "fnv_combat_strategy.h"
#include "CombatGroupStrategyFallBack.h"
#include "CombatGroupStrategyAdvance.h"
#include "CombatGroupStrategyFlank.h"
#include "CombatGroupStrategyAmbush.h"
#include <cstdio>
#include <cstring>
#include <utility>

namespace {
using Group = FnvCombat::GroupPrefix;
using Data = FnvCombat::Evaluation;
using FnvCombat::Position;
constexpr const char* strategyNames[] = {
    "COMBAT_GROUP_STRATEGY_FALLBACK", "COMBAT_GROUP_STRATEGY_ADVANCE",
    "COMBAT_GROUP_STRATEGY_FLANK", "COMBAT_GROUP_STRATEGY_AMBUSH"
};
CombatGroupStrategy* entries[4]{};
static_assert(sizeof(CombatGroupStrategy) == 2 * sizeof(void*), "strategy native vptr and 32-bit ID");

float DistanceSquared(Position a, Position b)
{
    const float x = a.x - b.x, y = a.y - b.y, z = a.z - b.z;
    return x * x + y * y + z * z;
}

bool HasAssignment(Group* group, int value)
{
    for (unsigned i = 0; i < group->members.iSize; ++i) {
        const auto& member = group->members.pBuffer[i];
        if (member.assignment == value)
            return member.actor != nullptr;
    }
    return false;
}
}

namespace FnvCombat {
// 009865f0, 00986670 compare the 32-bit form ID, not the actor address.
MemberEntry* FindMember(GroupPrefix* group, const Actor* actor)
{
    if (!group || !actor)
        return nullptr;
    const auto id = FormID(actor);
    for (unsigned i = 0; i < group->members.iSize; ++i) {
        auto& member = group->members.pBuffer[i];
        if (member.actor && FormID(member.actor) == id)
            return &member;
    }
    return nullptr;
}

int Assignment(GroupPrefix* group, const Actor* actor)
{
    auto* member = group && group->strategy ? FindMember(group, actor) : nullptr;
    return member ? member->assignment : 0;
}

// 009891d0: completion of a previous plan must not reset a new assignment.
void PlanFinished(GroupPrefix* group, const Actor* actor, unsigned required)
{
    if (!required || !group || !group->strategy)
        return;
    auto* member = FindMember(group, actor);
    if (member && static_cast<unsigned>(member->assignment) == required)
        member->assignment = 0;
}
}

// Return types on both sides of the 00990070 -> 0098fdf0 call are pointers.
CombatGroupStrategy* CreateCombatGroupStrategy(unsigned type)
{
    switch (type) {
    case 0: return new CombatGroupStrategyFallBack;
    case 1: return new CombatGroupStrategyAdvance;
    case 2: return new CombatGroupStrategyFlank;
    case 3: return new CombatGroupStrategyAmbush;
    default:
        std::fprintf(stderr, "COMBAT: Could not create combat group strategy of type %u\n", type);
        return nullptr;
    }
}

void CombatGroupStrategy_DeleteGroupStrategies()
{
    // PC vtables contain exactly three entries, none a deleting destructor.
    delete static_cast<CombatGroupStrategyFallBack*>(entries[0]);
    delete static_cast<CombatGroupStrategyAdvance*>(entries[1]);
    delete static_cast<CombatGroupStrategyFlank*>(entries[2]);
    delete static_cast<CombatGroupStrategyAmbush*>(entries[3]);
    for (auto*& item : entries)
        item = nullptr;
}

void CombatGroupStrategy_InitGroupStrategies()
{
    CombatGroupStrategy_DeleteGroupStrategies();
    try {
        for (unsigned i = 0; i < 4; ++i)
            entries[i] = CreateCombatGroupStrategy(i);
    } catch (...) {
        CombatGroupStrategy_DeleteGroupStrategies();
        throw;
    }
}

CombatGroupStrategy* CombatGroupStrategies_GetStrategy(int index)
{
    return unsigned(index) < 4 ? entries[index] : nullptr;
}

const char* FnvCombat::StrategyName(const CombatGroupStrategy* strategy)
{
    return strategy && unsigned(strategy->eType) < 4 ? strategyNames[strategy->eType] : nullptr;
}

CombatGroupStrategy* CombatGroupStrategy_GetCombatGroupStrategyByName(const char* name)
{
    // 00990250: uppercase the query, then strstr(full name, query), first hit wins.
    // The script's empty string case clears the forced choice before this call.
    if (!name)
        return nullptr;
    char query[260];
    strncpy_s(query, sizeof(query), name, _TRUNCATE);
    for (char* p = query; *p; ++p)
        if (*p >= 'a' && *p <= 'z')
            *p -= 'a' - 'A';
    for (unsigned i = 0; i < 4; ++i)
        if (std::strstr(strategyNames[i], query))
            return entries[i];
    return nullptr;
}

namespace FnvCombat {
Evaluation::Evaluation(GroupPrefix* group, float timestamp) : now(timestamp)
{
    for (unsigned i = 0; i < group->members.iSize; ++i) {
        Actor* actor = group->members.pBuffer[i].actor;
        MemberKind kind = Kind(actor);
        if (kind == MemberKind::Skip)
            continue;
        ++active;
        (kind == MemberKind::Melee ? melee : ranged).push_back({actor, i});
    }
}

static void ComputeDetection(GroupPrefix* group, Evaluation& data)
{
    for (unsigned i = 0; i < group->members.iSize; ++i) {
        int level;
        if (!Detection(group->members.pBuffer[i].actor, level))
            continue;
        if (level < data.minimum)
            data.minimum = level;
        // Both comparisons in the PC binary are signed JGE (00990615,
        // 00990629), even though the second accumulator starts at INT_MIN.
        if (level < data.maximum)
            data.maximum = level;
    }
}
int Evaluation::MinDetection(GroupPrefix* group)
{
    if (minimum == 0x7fffffff)
        ComputeDetection(group, *this);
    return minimum;
}
int Evaluation::MaxDetection(GroupPrefix* group)
{
    if (maximum == (-2147483647 - 1))
        ComputeDetection(group, *this);
    return maximum;
}
bool Evaluation::Intersecting(GroupPrefix* group)
{
    if (intersection == -1)
        intersection = TargetIntersection(group);
    return intersection == 1;
}

void Evaluation::SortRanged()
{
    if (ranged.size() < 2)
        return;
    std::vector<Position> positions;
    positions.reserve(ranged.size());
    Position center{};
    for (const auto& entry : ranged) {
        auto p = Coordinates(entry.actor);
        positions.push_back(p);
        center.x += p.x; center.y += p.y; center.z += p.z;
    }
    float inverse = 1.0f / float(positions.size());
    center.x *= inverse; center.y *= inverse; center.z *= inverse;
    std::vector<float> distances;
    distances.reserve(positions.size());
    for (const auto& p : positions)
        distances.push_back(DistanceSquared(p, center));
    // Preserve the PC selection sort's behavior on ties.
    for (size_t i = 0; i + 1 < ranged.size(); ++i) {
        size_t nearest = i;
        for (size_t j = i + 1; j < ranged.size(); ++j)
            if (distances[nearest] > distances[j])
                nearest = j;
        if (i != nearest) {
            std::swap(distances[i], distances[nearest]);
            std::swap(ranged[i], ranged[nearest]);
        }
    }
}

CombatGroupStrategy* FindStrategy(GroupPrefix* group, float now)
{
    if (StrategiesDisabled())
        return nullptr;
    Evaluation data(group, now);
    if (data.active < 2)
        return nullptr;
    for (auto* candidate : entries) {
        if (!candidate)
            continue;
        if (candidate == group->strategy)
            return candidate;
        if (candidate->CanExecute(group, &data)) {
            group->ResetAssignments();
            candidate->Execute(group, &data);
            return candidate;
        }
    }
    return nullptr;
}

void Force(GroupPrefix* group, CombatGroupStrategy* strategy, float now)
{
    group->strategy = strategy;
    if (strategy) {
        Evaluation data(group, now);
        group->ResetAssignments();
        strategy->Execute(group, &data);
        group->lastStrategy = strategy->eType;
        group->lastChosen = now;
    }
    group->forced = strategy != nullptr;
}

void Update(GroupPrefix* group, float now)
{
    if (group->members.iSize <= 1) {
        group->strategy = nullptr;
        group->forced = false;
        group->select.Start(now, 0.0f);
        return;
    }
    if (!group->forced && group->select.Ready(now)) {
        group->strategy = FindStrategy(group, now);
        group->select.Start(now, 5.0f);
        if (group->strategy) {
            group->lastStrategy = group->strategy->eType;
            group->lastChosen = now;
        }
    }
    if (group->strategy && group->validate.Ready(now)) {
        if (!group->strategy->Update(group)) {
            group->strategy = nullptr;
            group->forced = false;
        }
        group->validate.Start(now, 1.0f);
    }
}
}

bool CombatGroupStrategyFallBack::CanExecute(Group* group, Data* data)
{
    if (data->active < 2 || !data->Allows(group, 0, 30.0f))
        return false;
    if (data->strength == 0) {
        float sum = 0;
        for (unsigned i = 0; i < group->members.iSize; ++i)
            sum += FnvCombat::HealthRatio(group->members.pBuffer[i].actor);
        data->strength = sum / group->members.iSize;
    }
    return data->strength <= 0.33f;
}
void CombatGroupStrategyFallBack::Execute(Group* group, Data*)
{
    for (unsigned i = 0; i < group->members.iSize; ++i)
        group->members.pBuffer[i].assignment = 2;
}
bool CombatGroupStrategyFallBack::Update(Group* group) { return HasAssignment(group, 2); }

bool CombatGroupStrategyAdvance::CanExecute(Group* group, Data* data)
{
    if (data->ranged.size() < 2 || !data->Allows(group, 1, 60.0f) || data->MinDetection(group) <= 0)
        return false;
    for (const auto& member : data->ranged) {
        Actor* target = FnvCombat::CurrentTarget(member.actor);
        if (target && DistanceSquared(FnvCombat::Coordinates(member.actor),
                                      FnvCombat::Coordinates(target)) < 1048576.0f)
            return false;
    }
    return true;
}
void CombatGroupStrategyAdvance::Execute(Group* group, Data* data)
{
    for (const auto& member : data->ranged)
        group->members.pBuffer[member.index].assignment = 4;
}
bool CombatGroupStrategyAdvance::Update(Group* group) { return HasAssignment(group, 4); }

bool CombatGroupStrategyFlank::CanExecute(Group* group, Data* data)
{
    return data->active >= 3 && !data->ranged.empty() && data->Allows(group, 2, 30.0f)
        && data->MaxDetection(group) > 0 && !data->Intersecting(group);
}
void CombatGroupStrategyFlank::Execute(Group* group, Data* data)
{
    for (const auto& member : data->melee)
        group->members.pBuffer[member.index].assignment = 1;
    if (!data->active)
        return;
    const float ratio = float(data->ranged.size()) / float(data->active);
    const unsigned count = ratio > 0.5f ? unsigned((ratio - 0.5) * data->ranged.size()) : 0;
    if (count) {
        data->SortRanged();
        for (size_t i = data->ranged.size() - count; i < data->ranged.size(); ++i)
            group->members.pBuffer[data->ranged[i].index].assignment = 1;
    }
}
bool CombatGroupStrategyFlank::Update(Group* group)
{
    bool found = false;
    for (unsigned i = 0; i < group->members.iSize; ++i) {
        auto& member = group->members.pBuffer[i];
        if (member.assignment == 1) {
            if (FnvCombat::NearTarget(group, member.actor, 384.0f))
                member.assignment = 0;
            else
                found = true;
        }
    }
    return found;
}

bool CombatGroupStrategyAmbush::CanExecute(Group* group, Data* data)
{
    return data->active >= 2 && data->Allows(group, 3, 60.0f)
        && data->MaxDetection(group) > 0 && !data->Intersecting(group);
}
void CombatGroupStrategyAmbush::Execute(Group* group, Data*)
{
    for (unsigned i = 0; i < group->members.iSize; ++i)
        group->members.pBuffer[i].assignment = i < (group->members.iSize >> 1) ? 2 : 3;
}
bool CombatGroupStrategyAmbush::Update(Group* group) { return HasAssignment(group, 3); }
