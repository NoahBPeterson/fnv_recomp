// Game boundary for 00990320. Group and member storage is shared with
// the manager. The CombatState owner supplies its three scalar fields.
#include "fnv_combat_strategy.h"
#include "TESObjectCELL.h"
#include <cmath>
#include <cstring>

extern Setting g_011f18d8;

namespace FnvCombat {
bool ReadStrategyState(const CombatState*, bool&, bool&, int&);
unsigned FormID(const Actor* actor) { return actor->iFormID; }

unsigned MemberCount(ActorCombatGroup* group) { return group ? group->GetCount() : 0; }
void ForceStrategy(ActorCombatGroup* group, CombatGroupStrategy* strategy)
{
    Force(reinterpret_cast<GroupPrefix*>(group), strategy, CurrentTime());
}
void UpdateStrategy(ActorCombatGroup* group)
{
    Update(reinterpret_cast<GroupPrefix*>(group), CurrentTime());
}

bool StrategiesDisabled() { return *g_011f18d8.Bool(); }
static CombatState* StateFor(Actor* actor)
{
    auto* controller = actor ? actor->GetCombatController() : nullptr;
    return controller ? controller->combat : nullptr;
}
MemberKind Kind(Actor* actor)
{
    bool skip, melee;
    int level;
    if (!ReadStrategyState(StateFor(actor), skip, melee, level) || skip)
        return MemberKind::Skip;
    return melee ? MemberKind::Melee : MemberKind::Ranged;
}
bool Detection(Actor* actor, int& level)
{
    bool skip, melee;
    return ReadStrategyState(StateFor(actor), skip, melee, level);
}
float HealthRatio(Actor* actor)
{
    const auto health = static_cast<ActorValue::Index>(16);
    const float current = actor->GetCurrentActorValue(health);
    return current / actor->GetBaseActorValue(health);
}
Actor* CurrentTarget(Actor* actor)
{
    auto* controller = actor->GetCombatController();
    return controller ? controller->pTarget : nullptr;
}
Position Coordinates(Actor* actor)
{
    auto* pos = static_cast<const TESObjectREFR*>(actor)->GetPos();
    return {pos->x, pos->y, pos->z};
}
static Actor* TargetAt(GroupPrefix* group, unsigned index)
{
    Actor* actor;
    std::memcpy(&actor, group->targets.pBuffer[index].pActor, sizeof(actor));
    return actor;
}
static void* Space(Actor* actor)
{
    // 00575ca0 compares worlds for exterior cells, actual cells indoors.
    if (auto* cell = actor->pParentCell) {
        if (auto* world = cell->GetParentWorldSpace())
            return world;
        return cell;
    }
    auto* persistent = actor->m_Extra.GetPersistentCell();
    return persistent ? persistent->GetParentWorldSpace() : nullptr;
}
static Position Difference(Position a, Position b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
static Position Plus(Position a, Position b) { return {a.x+b.x, a.y+b.y, a.z+b.z}; }
static Position Times(Position a, float s) { return {a.x*s, a.y*s, a.z*s}; }
static float Dot(Position a, Position b) { return a.x*b.x + a.y*b.y + a.z*b.z; }

bool NearTarget(GroupPrefix* group, Actor* member, float radius)
{
    const auto point = Coordinates(member);
    void* space = Space(member);
    for (unsigned i = 0; i < group->targets.iSize; ++i) {
        auto* target = TargetAt(group, i);
        if (!target || Space(target) != space)
            continue;
        auto delta = Difference(point, Coordinates(target));
        if (Dot(delta, delta) < radius * radius)
            return true;
    }
    return false;
}

bool TargetIntersection(GroupPrefix* group)
{
    const auto members = group->members.iSize, targets = group->targets.iSize;
    if (!members || !targets || (members == 1 && targets == 1))
        return false;
    std::vector<Position> a(members), b(targets);
    Position centerA{}, centerB{};
    for (unsigned i = 0; i < members; ++i) {
        a[i] = Coordinates(group->members.pBuffer[i].actor);
        centerA = Plus(centerA, a[i]);
    }
    for (unsigned i = 0; i < targets; ++i) {
        b[i] = Coordinates(TargetAt(group, i));
        centerB = Plus(centerB, b[i]);
    }
    const auto total = Times(Plus(centerA, centerB), 1.0f / (members + targets));
    centerA = Times(centerA, 1.0f / members);
    centerB = Times(centerB, 1.0f / targets);
    auto direction = Difference(centerB, centerA);
    float distance = std::sqrt(Dot(Difference(total, centerA), direction));
    float length = std::sqrt(Dot(direction, direction));
    if (length > 0)
        direction = Times(direction, 1.0f / length);
    const auto base = Plus(centerA, Times(direction, distance));
    const auto normal = Difference(centerA, base);
    const auto ratio = [&](const std::vector<Position>& list) {
        unsigned count = 0;
        for (auto& point : list)
            if (Dot(Difference(point, base), normal) < 0)
                ++count;
        return float(count) / float(list.size());
    };
    float first = ratio(a), second = ratio(b);
    return (first > 0.33f && second > 0.33f) || (first < 0.67f && second < 0.67f);
}
}
