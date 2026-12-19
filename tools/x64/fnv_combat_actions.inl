// Win32/Win64 owner for 00979bd0, 00979c80, 0097a990 and 0097aa40.
// This is included after the real factory and its concrete declarations.
#include "BSSimpleList.h"
#include "CombatController.h"
#include "CombatWorldStateArray.h"
#include <cstring>
#include <memory>
#include <stdexcept>

static_assert(sizeof(CombatAction) == (sizeof(void*) == 4 ? 44 : 80), "action layout");
static_assert(sizeof(FnvActionState) == 8, "two fixed-width state values");
static_assert(sizeof(CombatWorldStateListNode) == 2 * sizeof(void*), "state list stride");

namespace FnvActions {
// 011a4280 is name, initial cost, flags. The type order also gives a
// well-defined C++ delete for a base with five non-destructor virtual slots.
struct Definition {
    CombatAction::COMBAT_ACTION type;
    char name[64];
    float cost;
    unsigned flags;
    void (*destroy)(CombatAction*);
};

template<class T>
void Delete(CombatAction* action)
{
    static_assert(sizeof(T) == sizeof(CombatAction), "PC action subclass adds no fields");
    delete static_cast<T*>(action);
}

#define ACTION(id, cls, cost, flags) {CombatAction::id, #id, cost, flags, Delete<cls>},
Definition definitions[] = {
    ACTION(COMBAT_ACTION_ATTACK_RANGED_EXPLOSIVE, CombatActionAttackRangedExplosive, 1.50f, 1)
    ACTION(COMBAT_ACTION_ATTACK_RANGED_EXPLOSIVE_FROM_COVER, CombatActionAttackRangedExplosiveFromCover, 1.00f, 1)
    ACTION(COMBAT_ACTION_ATTACK_RANGED, CombatActionAttackRanged, 1.50f, 1)
    ACTION(COMBAT_ACTION_ATTACK_RANGED_FROM_COVER, CombatActionAttackRangedFromCover, 1.00f, 1)
    ACTION(COMBAT_ACTION_ATTACK_GRENADE, CombatActionAttackGrenade, 1.50f, 1)
    ACTION(COMBAT_ACTION_ATTACK_GRENADE_FLUSH_TARGET, CombatActionAttackGrenadeFlushTarget, 1.25f, 1)
    ACTION(COMBAT_ACTION_ATTACK_GRENADE_FROM_COVER, CombatActionAttackGrenadeFromCover, 1.00f, 1)
    ACTION(COMBAT_ACTION_ATTACK_MELEE, CombatActionAttackMelee, 2.00f, 1)
    ACTION(COMBAT_ACTION_ATTACK_HAND_TO_HAND, CombatActionAttackHandToHand, 2.00f, 1)
    ACTION(COMBAT_ACTION_MOVE, CombatActionMove, 0.00f, 0)
    ACTION(COMBAT_ACTION_MOVE_AND_SWITCH_TO_MELEE, CombatActionMoveAndSwitchToMelee, 0.00f, 0)
    ACTION(COMBAT_ACTION_MOVE_AND_ATTACK_RANGED, CombatActionMoveAndAttackRanged, 0.00f, 0)
    ACTION(COMBAT_ACTION_MOVE_AND_ATTACK_RANGED_EXPLOSIVE, CombatActionMoveAndAttackRangedExplosive, 0.00f, 0)
    ACTION(COMBAT_ACTION_MOVE_AND_ATTACK_GRENADE, CombatActionMoveAndAttackGrenade, 0.00f, 0)
    ACTION(COMBAT_ACTION_DRAW_WEAPON, CombatActionDrawWeapon, 1.00f, 2)
    ACTION(COMBAT_ACTION_SWITCH_WEAPON, CombatActionSwitchWeapon, 2.00f, 2)
    ACTION(COMBAT_ACTION_AVOID_THREAT, CombatActionAvoidThreat, 0.00f, 0)
    ACTION(COMBAT_ACTION_SEARCH, CombatActionSearch, 3.00f, 1)
    ACTION(COMBAT_ACTION_INVESTIGATE, CombatActionInvestigate, 1.00f, 1)
    ACTION(COMBAT_ACTION_DODGE, CombatActionDodge, 0.10f, 0)
    ACTION(COMBAT_ACTION_IGNORE_BLOCKED_TARGET, CombatActionIgnoreBlockedTarget, 1.50f, 2)
    ACTION(COMBAT_ACTION_FLEE, CombatActionFlee, 0.00f, 1)
    ACTION(COMBAT_ACTION_ACTIVATE_COMBAT_ITEM, CombatActionActivateCombatItem, 1.00f, 0)
    ACTION(COMBAT_ACTION_USE_COMBAT_ITEM, CombatActionUseCombatItem, 1.00f, 0)
    ACTION(COMBAT_ACTION_ACQUIRE_LINE_OF_SIGHT, CombatActionAcquireLineOfSight, 2.00f, 0)
    ACTION(COMBAT_ACTION_HIDE, CombatActionHide, 1.00f, 0)
    ACTION(COMBAT_ACTION_APPROACH_TARGET, CombatActionApproachTarget, 1.00f, 0)
};
#undef ACTION
static_assert(sizeof(definitions) / sizeof(*definitions) == CombatAction::COMBAT_ACTION_COUNT, "factory table");

void Clear(CombatWorldStateListNode& head)
{
    auto* node = &head;
    while (node) {
        auto* next = node->next;
        delete node->item;
        if (node != &head)
            delete node;
        node = next;
    }
    head = {};
}
}

CombatAction::CombatAction(COMBAT_ACTION type)
    : ExecutionConditions{}, Preconditions{}, Effects{}, PossibleEffects{},
      eType(type), iFlags(FnvActions::definitions[type].flags) {}

CombatAction::~CombatAction()
{
    FnvActions::Clear(Effects);
    FnvActions::Clear(ExecutionConditions);
    FnvActions::Clear(Preconditions);
    FnvActions::Clear(PossibleEffects);
}

void CombatWorldStateListNode::CombatWorldStateList_AddWorldState(int index, int value)
{
    std::unique_ptr<FnvActionState> state(new FnvActionState{index, value});
    auto* tail = this;
    if (tail->item) {
        while (tail->next)
            tail = tail->next;
        tail->next = new CombatWorldStateListNode{};
        tail = tail->next;
    }
    tail->item = state.release();
}

void CombatWorldStateListNode::CombatWorldStateList_RemoveWorldState(int index)
{
    CombatWorldStateListNode* before = nullptr;
    for (auto* node = this; node; before = node, node = node->next) {
        if (!node->item || node->item->index != index)
            continue;
        delete node->item;
        if (before) {
            before->next = node->next;
            delete node;
        } else {
            auto* successor = next;
            *this = successor ? *successor : CombatWorldStateListNode{};
            delete successor;
        }
        break; // only the first matching state (009aa340)
    }
}

CombatWorldStateListNode* CombatWorldStateListNode::GetNext() { return next; }
CombatWorldStateListNode* CombatWorldStateListNode::operator->() { return this; }

bool CombatAction::HasRequirement(int index, int* value)
{
    for (auto* node = &Preconditions; node; node = node->next) {
        if (node->item && node->item->index == index) {
            *value = node->item->value;
            return true;
        }
    }
    return false;
}

bool CombatAction::CanExecute(CombatController* controller, CombatWorldStateArray* states, int value)
{
    for (auto* node = &ExecutionConditions; node; node = node->next) {
        auto* condition = node->item;
        if (condition && !states->CombatWorldStateArray_IsTrue(
                condition->index, condition->value == -1 ? value : condition->value))
            return false;
    }
    int location;
    if (HasRequirement(1, &location)) {
        // 005e3fc0 -> 00979f70: the second planner pointer owns the link index.
        struct PlannerPrefix { void* owner; unsigned* link; };
        auto* planner = static_cast<PlannerPrefix*>(controller->pCombatPlannerData);
        *planner->link = static_cast<unsigned>(location);
    }
    return true;
}

// These are the PC defaults (008d0600, 0080f7d0), not fallbacks for
// missing derived behavior. Derived overrides come from the dispatch table.
void CombatAction::ExecuteAction(CombatController*, int) {}
bool CombatAction::IsActionValid(CombatController*, int) { return true; }
char* CombatAction::GetCombatActionName() { return FnvActions::definitions[eType].name; }
float CombatAction::GetCost_00979e40(CombatController*, int) { return FnvActions::definitions[eType].cost; }
float CombatAction::GetCost(CombatController* c, int value) { return GetCost_00979e40(c, value); }
void CombatAction::GetDebugText(char* dest, unsigned capacity, int)
{
    if (dest && capacity)
        strncpy_s(dest, capacity, GetCombatActionName(), _TRUNCATE);
}
void CombatAction::DescribeAction(char* dest, unsigned capacity, int value)
{
    GetDebugText(dest, capacity, value);
}

namespace fnv_0097abd0 {
bool CombatAction_SetCombatActionCost(char* name, float cost)
{
    for (auto& definition : FnvActions::definitions) {
        if (!_stricmp(name, definition.name)) {
            definition.cost = cost;
            return true;
        }
    }
    return false;
}
}

using ActionList = BSSimpleList<CombatAction*>;
ActionList* DAT_011f13d0[20]{};
CombatAction* DAT_011f1420[CombatAction::COMBAT_ACTION_COUNT]{};

template<> BSSimpleList<CombatAction*>::BSSimpleList() : m_item(nullptr), m_pkNext(nullptr) {}
template<> BSSimpleList<CombatAction*>::~BSSimpleList();

template<> void BSSimpleList<CombatAction*>::RemoveAll()
{
    m_item = nullptr;
    while (m_pkNext) {
        auto* current = m_pkNext;
        m_pkNext = current->m_pkNext;
        current->m_pkNext = nullptr;
        delete current;
    }
}

template<> BSSimpleList<CombatAction*>::~BSSimpleList() { RemoveAll(); }

template<> void BSSimpleList<CombatAction*>::AddTail(CombatAction*& action)
{
    auto* tail = this;
    if (tail->m_item) {
        while (tail->m_pkNext)
            tail = tail->m_pkNext;
        tail->m_pkNext = new ActionList;
        tail = tail->m_pkNext;
    }
    tail->m_item = action;
}

void DestroyCombatActionTables()
{
    for (auto*& action : DAT_011f1420) {
        if (action) {
            FnvActions::definitions[action->eType].destroy(action);
            action = nullptr;
        }
    }
    for (auto*& list : DAT_011f13d0) {
        delete list;
        list = nullptr;
    }
}

void InitCombatActions()
{
    DestroyCombatActionTables();
    try {
        for (auto& entry : FnvActions::definitions) {
            auto* action = CombatAction::CreateCombatAction(entry.type);
            DAT_011f1420[entry.type] = action;
            if (!action)
                continue;
            for (auto* effect = &action->Effects; effect && effect->item; effect = effect->next) {
                int index = effect->item->index;
                if (static_cast<unsigned>(index) >= 20)
                    throw std::out_of_range("combat action effect");
                // 0097ab30 is the original lazy list allocation and append.
                CombatActionAttackRangedExplosive::Execute(index, action);
            }
        }
    } catch (...) {
        DestroyCombatActionTables();
        throw;
    }
}
