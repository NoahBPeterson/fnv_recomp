// Real array, manager, target and reservation methods; only the actor and controller
// inputs are field fixtures. A full gameplay world isn't part of this Win32 test.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "fnv_combat_storage.h"
#include "fnv_combat_maps.inl"
#include "fnv_combat_api.h"
#include "fnv_combat_group.h"
#include "ActorCombatGroup.h"
#include "Actor.h"
#include "CombatController.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "combat_target_bodies.inl"

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "target:%d %s\n", __LINE__, #expr); std::abort(); } } while (false)

namespace {
struct ActorInput {
    unsigned char pad[12];
    unsigned id;
    Actor* actor() { return reinterpret_cast<Actor*>(this); }
};
struct ControllerInput {
    unsigned char pad[0x80];
    ActorCombatGroup* group;
    unsigned char other[0x38];
    Actor* attacker;
    CombatController* controller() { return reinterpret_cast<CombatController*>(this); }
};
static_assert(offsetof(ActorInput, id) == offsetof(Actor, iFormID), "actor form ID");
static_assert(offsetof(ControllerInput, group) == offsetof(CombatController, m_pCombatData), "group");
static_assert(offsetof(ControllerInput, attacker) == offsetof(CombatController, m_pkAttacker), "attacker");

void SetTarget(CombatTarget& target, Actor* actor, unsigned char tag)
{
    std::memset(target.pActor, tag, sizeof(target.pActor));
    std::memcpy(target.pActor, &actor, sizeof(actor));
}
}

void CheckCombatTargets(CombatManager& manager)
{
    FnvCombat::GroupPrefix storage{};
    storage.slot = 4;
    auto* group = reinterpret_cast<ActorCombatGroup*>(&storage);
    ActorInput a{}, b{}, c{}, missing{};
    a.id = b.id = 0x23456;
    c.id = 0xAC11;
    missing.id = 0x431;
    auto& members = storage.members;
    members.pBuffer = members._Allocate(1);
    members.iSize = members.SimpleArrayStorage = 1;
    new (members.pBuffer) FnvCombat::MemberEntry{};
    members.pBuffer[0].actor = missing.actor();
    CHECK(!group->CombatGroup_GetTargetCount());
    CHECK(!group->CombatGroup_IsTarget(missing.actor()));
    auto& targets = storage.targets;
    CombatTarget* buffer = targets.pBuffer = targets._Allocate(3);
    targets.SimpleArrayStorage = targets.iSize = 3;
    for (unsigned i = 0; i < 3; ++i)
        new (buffer + i) CombatTarget{};
    SetTarget(buffer[0], a.actor(), 1);
    SetTarget(buffer[1], b.actor(), 2);
    SetTarget(buffer[2], c.actor(), 3);
    CHECK(group->CombatGroup_GetTargetCount() == 3);
    CHECK(group->CombatGroup_GetTarget(1) == b.actor());
    CHECK(group->CombatGroup_GetCombatTarget(1) == buffer + 1);
    CHECK(group->CombatGroup_GetCombatTargetForActor(b.actor()) == buffer);
    CHECK(group->CombatGroup_GetCombatTargetForNumericID(c.id) == buffer + 2);
    CHECK(!group->CombatGroup_IsTarget(missing.actor()));

    ControllerInput requester{}, occupied{}, neutral{};
    requester.group = group;
    occupied.attacker = c.actor();
    neutral.attacker = missing.actor();
    ReservedCoverLocation location{};
    auto& slots = location.reservations;
    slots.pBuffer = slots._Allocate(2);
    slots.SimpleArrayStorage = 2;
    new (slots.pBuffer) CoverReservation{neutral.controller(), nullptr};
    new (slots.pBuffer + 1) CoverReservation{occupied.controller(), nullptr};
    CHECK(location.CanReserveCoverLocation(requester.controller()));
    slots.iSize = 1;
    CHECK(location.CanReserveCoverLocation(requester.controller()));
    CHECK(!location.CanReserveCoverLocation(neutral.controller()));
    slots.iSize = 2;
    CHECK(location.CanReserveCoverLocation(nullptr));
    CHECK(!location.CanReserveCoverLocation(requester.controller()));

    manager.TargetLocalActor(a.actor(), group);
    manager.TargetLocalActor(b.actor(), group);
    auto* map = manager.pLocalActorTargetingMap;
    unsigned __int64 mask;
    group->RemoveByTarget(missing.actor());
    CHECK(targets.iSize == 3 && map->GetCount() == 2);
    const CombatTarget last = buffer[2];
    group->RemoveByTarget(b.actor());
    CHECK(targets.iSize == 2 && group->CombatGroup_GetTarget(0) == a.actor());
    CHECK(std::memcmp(&last, buffer + 1, sizeof(last)) == 0);
    CHECK(map->GetAt(b.actor(), mask) && mask == 0);
    CHECK(map->GetAt(a.actor(), mask) && mask == 16);
    group->RemoveByTarget(c.actor());
    CHECK(location.CanReserveCoverLocation(requester.controller()));
    CHECK(targets.iSize == 1 && group->CombatGroup_IsTarget(b.actor()));
    group->RemoveByTarget(a.actor());
    CHECK(!targets.iSize && !group->CombatGroup_IsTarget(b.actor()));
    CHECK(map->GetAt(a.actor(), mask) && mask == 0);
    manager.RemoveLocalActor(a.actor());
    manager.RemoveLocalActor(b.actor());
    CHECK(map->IsEmpty());

    SetTarget(buffer[0], a.actor(), 1);
    SetTarget(buffer[1], b.actor(), 2);
    targets.MoveItems(buffer + 1, buffer, 2);
    CHECK(FnvCombat::TargetActor(buffer[1]) == a.actor() && FnvCombat::TargetActor(buffer[2]) == b.actor());
    targets.MoveItems(buffer, buffer + 1, 2);
    CHECK(FnvCombat::TargetActor(buffer[0]) == a.actor() && FnvCombat::TargetActor(buffer[1]) == b.actor());
    targets.iSize = 3;
    buffer[2] = last;
    targets.RemoveFast(0, 2);
    CHECK(targets.iSize == 1 && std::memcmp(&last, buffer, sizeof(last)) == 0);
}
