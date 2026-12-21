// Win32 only. Actor input and distance-query observations live in this test,
// never in the game build. The procedures and their getters come from source.
#include <cassert>
#include <cstddef>
#include <cstring>
#include "Actor.h"
#include "CombatController.h"
#include "CombatProcedureAttackMelee.h"
#include "CombatDistance.h"

static_assert(sizeof(void*) == 4 && offsetof(CombatProcedureAttackMelee, fFacingTargetDistance) == 0x5c);
static_assert(offsetof(CombatProcedure, pCombatController) == 4);

namespace {
struct Body {
    alignas(Actor) unsigned char storage[sizeof(Actor)]{};
    NiPoint3 position;
    Actor* actor() { return reinterpret_cast<Actor*>(storage); }
};
Body attacker{}, target{};
unsigned moveFlags, queries, headings;
float headingX, headingZ;

NiPoint3* __fastcall position(Actor* self)
{
    assert(self == attacker.actor() || self == target.actor());
    return self == target.actor() ? &target.position : &attacker.position;
}

void __fastcall heading(Actor* self, void*, NiPoint3& out)
{
    assert(self == target.actor());
    ++headings;
    out.x = headingX;
    out.y = 0;
    out.z = headingZ;
}
}

unsigned int Actor::GetActorStateFlags()
{
    assert(this == target.actor());
    return moveFlags;
}

float __cdecl CombatUtilities_GetDistanceBetweenFacingActors(Actor* first, Actor* second, bool melee)
{
    assert(first == attacker.actor() && second == target.actor() && !melee);
    ++queries;
    return 5.0f;
}

#include "melee_bodies.inl"

int main()
{
    // Position and heading callbacks occupy the slots the PC calls.
    void* slots[0x2ac / 4 + 1]{};
    slots[0x1f4 / 4] = reinterpret_cast<void*>(&position);
    slots[0x2ac / 4] = reinterpret_cast<void*>(&heading);
    auto* table = slots;
    std::memcpy(attacker.storage, &table, sizeof(table));
    std::memcpy(target.storage, &table, sizeof(table));
    alignas(CombatController) unsigned char control[sizeof(CombatController)]{};
    auto* controller = reinterpret_cast<CombatController*>(control);
    alignas(CombatProcedureAttackMelee) unsigned char bytes[sizeof(CombatProcedureAttackMelee)]{};
    auto* proc = reinterpret_cast<CombatProcedureAttackMelee*>(bytes);
    proc->pCombatController = controller;
    controller->m_pkAttacker = attacker.actor();
    proc->fFacingTargetDistance = -1;
    assert(!proc->IsTargetMovingAway());
    controller->pTarget = target.actor();
    moveFlags = 0x10;
    assert(!proc->IsTargetMovingAway());
    assert(!queries && !headings && proc->fFacingTargetDistance == -1);

    moveFlags = 1;
    target.position.x = 5;
    headingX = -1;
    headingZ = 100;
    assert(!proc->IsTargetMovingAway());    // 4 < 5, vertical heading ignored
    assert(queries == 1 && headings == 1 && proc->fFacingTargetDistance == 5);
    headingX = 1;
    assert(proc->IsTargetMovingAway());     // 6 > 5
    headingX = 0;
    assert(proc->IsTargetMovingAway());     // equality counts
    target.position.x = 3;
    assert(!proc->IsTargetMovingAway());
    target.position.z = 4;
    assert(proc->IsTargetMovingAway());     // actual elevation still counts
    assert(queries == 1 && headings == 5);
    proc->fFacingTargetDistance = 0;
    assert(proc->GetFacingTargetDistance() == 0 && queries == 1);
    proc->fFacingTargetDistance = -2;
    assert(proc->GetFacingTargetDistance() == 5 && queries == 2);
}
