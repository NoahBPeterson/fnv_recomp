// Linked with the actual generated combatgroupstrategy.obj. Supply actor
// inputs rather than constructing a game, player, and rendering world.
#include "fnv_combat_array.inl"
#include "fnv_combat_strategy.h"
#include "CombatGroupStrategy.h"
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <typeinfo>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "strategy:%d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

namespace {
struct Sample {
    FnvCombat::MemberKind kind;
    float health;
    FnvCombat::Position position;
    int detection;
    Actor* target;
    bool near;
    unsigned id;
};
bool disabled = true;
Sample& Input(Actor* actor) { return *reinterpret_cast<Sample*>(actor); }
}

namespace FnvCombat {
bool StrategiesDisabled() { return disabled; }
unsigned FormID(const Actor* member) { return reinterpret_cast<const Sample*>(member)->id; }
MemberKind Kind(Actor* member) { return Input(member).kind; }
bool Detection(Actor* member, int& level) { level = Input(member).detection; return true; }
float HealthRatio(Actor* member) { return Input(member).health; }
Position Coordinates(Actor* member) { return Input(member).position; }
Actor* CurrentTarget(Actor* member) { return Input(member).target; }
bool TargetIntersection(GroupPrefix*) { std::abort(); } // Unreachable with PC max sentinel.
bool NearTarget(GroupPrefix*, Actor* actor, float radius)
{
    CHECK(radius == 384.0f);
    return Input(actor).near;
}
}

int main()
{
    using namespace FnvCombat;
    const char* names[] = { "FaLLbACK", "advance", "flanK", "Ambush" };
    GroupPrefix group{};
    Sample samples[6]{};
    auto* members = group.members._Allocate(5);
    group.members.pBuffer = members;
    group.members.SimpleArrayStorage = group.members.iSize = 5;
    for (unsigned i = 0; i < 5; ++i) {
        samples[i] = { MemberKind::Ranged, 1.0f, {float(i),0,0}, 12, nullptr, false, 0xfe000100u + i };
        members[i] = { reinterpret_cast<Actor*>(&samples[i]), 0, 0, 0, nullptr };
    }
    samples[4].position.x = 100;
    samples[5].position.x = 1024;
    CombatGroupStrategy_InitGroupStrategies();
    CombatGroupStrategy_InitGroupStrategies();
    for (int i = 0; i < 4; ++i) {
        auto* strategy = CombatGroupStrategies_GetStrategy(i);
        CHECK(strategy && strategy->eType == i);
        CHECK(CombatGroupStrategy_GetCombatGroupStrategyByName(names[i]) == strategy);
        CHECK(CombatGroupStrategy_GetCombatGroupStrategyByName(StrategyName(strategy)) == strategy);
        std::printf("%d %s %s\n", i, StrategyName(strategy), typeid(*strategy).name());
    }
    CHECK(!CombatGroupStrategies_GetStrategy(-1) && !CombatGroupStrategies_GetStrategy(4));
    CHECK(!CombatGroupStrategy_GetCombatGroupStrategyByName("does_not_exist"));
    CHECK(CombatGroupStrategy_GetCombatGroupStrategyByName("group_") == CombatGroupStrategies_GetStrategy(0));

    auto* fallback = CombatGroupStrategies_GetStrategy(0);
    auto* advance = CombatGroupStrategies_GetStrategy(1);
    auto* flank = CombatGroupStrategies_GetStrategy(2);
    auto* ambush = CombatGroupStrategies_GetStrategy(3);
    CHECK(!FindStrategy(&group, 1));
    disabled = false;
    samples[0].target = reinterpret_cast<Actor*>(&samples[5]);
    samples[1].kind = MemberKind::Skip;
    samples[2].kind = MemberKind::Melee;
    CHECK(FindStrategy(&group, 1) == advance);
    CHECK(members[0].assignment == 4 && !members[1].assignment && !members[2].assignment);
    CHECK(members[3].assignment == 4 && members[4].assignment == 4);
    samples[5].position.x = 1023;
    CHECK(!FindStrategy(&group, 1));
    samples[0].target = nullptr;
    for (auto& sample : samples)
        sample.health = 0.2f;
    Update(&group, 10);
    CHECK(group.strategy == fallback && !group.forced && group.lastChosen == 10);
    for (unsigned i = 0; i < 5; ++i)
        CHECK(members[i].assignment == 2);
    Sample copy = samples[3];
    const auto* sameId = reinterpret_cast<const Actor*>(&copy);
    CHECK(FindMember(&group, sameId) == members + 3);
    CHECK(Assignment(&group, sameId) == 2 && !Assignment(nullptr, sameId));
    CHECK(!Assignment(&group, reinterpret_cast<const Actor*>(&samples[5])));
    PlanFinished(&group, sameId, 0);
    PlanFinished(&group, sameId, 1);
    CHECK(members[3].assignment == 2);
    group.strategy = nullptr;
    CHECK(!Assignment(&group, sameId));
    PlanFinished(&group, sameId, 2);
    CHECK(members[3].assignment == 2);
    group.strategy = fallback;
    PlanFinished(&group, sameId, 2);
    CHECK(!Assignment(&group, sameId) && members[2].assignment == 2 && members[4].assignment == 2);
    group.ResetAssignments();
    Update(&group, 11);
    CHECK(group.strategy == fallback);
    Update(&group, 12);
    CHECK(!group.strategy);
    CHECK(FindStrategy(&group, 40) == advance);
    CHECK(FindStrategy(&group, 41) == fallback);

    disabled = true;
    Force(&group, ambush, 50);
    CHECK(group.forced && group.lastStrategy == 3 && group.lastChosen == 50);
    for (unsigned i = 0; i < 5; ++i)
        CHECK(members[i].assignment == (i < 2 ? 2 : 3));
    Update(&group, 60);
    CHECK(group.strategy == ambush && group.forced);
    Force(&group, nullptr, 61);
    CHECK(!group.forced && !group.strategy);

    samples[1].kind = MemberKind::Ranged;
    Force(&group, flank, 70);
    CHECK(members[2].assignment == 1 && members[4].assignment == 1);
    CHECK(!members[0].assignment && !members[1].assignment && !members[3].assignment);
    samples[2].near = true;
    Update(&group, 72);
    CHECK(group.strategy == flank && !members[2].assignment && members[4].assignment == 1);
    samples[4].near = true;
    Update(&group, 74);
    CHECK(!group.strategy && !group.forced);
    Force(&group, fallback, 76);
    group.members.iSize = 1;
    Update(&group, 77);
    CHECK(!group.strategy && !group.forced && group.select.interval == 0);
    CombatGroupStrategy_DeleteGroupStrategies();
    CombatGroupStrategy_DeleteGroupStrategies();
    for (int i = 0; i < 4; ++i)
        CHECK(!CombatGroupStrategies_GetStrategy(i));
    return 0;
}
