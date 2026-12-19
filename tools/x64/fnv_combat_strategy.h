#pragma once
#include "fnv_combat_group.h"
#include <vector>

namespace FnvCombat {
// 00990320 builds one temporary record per eligible member, retaining
// the actor's original group index when the ranged list is reordered.
struct StrategyMember {
    Actor* actor;
    unsigned index;
};
static_assert(sizeof(StrategyMember) == sizeof(void*) * 2, "strategy index record");
struct Position { float x, y, z; };
struct Evaluation {
    std::vector<StrategyMember> ranged, melee;
    unsigned active = 0;
    int intersection = -1, minimum = 0x7fffffff, maximum = (-2147483647 - 1);
    float strength = 0;
    float now;
    explicit Evaluation(GroupPrefix* group, float now);
    int MinDetection(GroupPrefix*);
    int MaxDetection(GroupPrefix*);
    bool Intersecting(GroupPrefix*);
    void SortRanged();
    bool Allows(const GroupPrefix* group, unsigned type, float timeout) const
    {
        return group->lastChosen == 0 || group->lastStrategy != type || now - group->lastChosen > timeout;
    }
};

// Actor/scene queries stay outside the registry and dispatch implementation.
enum class MemberKind { Skip, Ranged, Melee };
unsigned FormID(const Actor* actor);
MemberEntry* FindMember(GroupPrefix* group, const Actor* actor);
int Assignment(GroupPrefix* group, const Actor* actor);
void PlanFinished(GroupPrefix* group, const Actor* actor, unsigned required);
MemberKind Kind(Actor* member);
bool Detection(Actor* member, int& level);
float HealthRatio(Actor* member);
Position Coordinates(Actor* member);
Actor* CurrentTarget(Actor* member);
bool TargetIntersection(GroupPrefix* group);
bool NearTarget(GroupPrefix* group, Actor* member, float radius);
float CurrentTime();
bool StrategiesDisabled();
CombatGroupStrategy* FindStrategy(GroupPrefix* group, float now);
void Force(GroupPrefix* group, CombatGroupStrategy* strategy, float now);
void Update(GroupPrefix* group, float now);
}
