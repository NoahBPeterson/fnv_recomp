// Included at the end of the isolated native registration slice.
#include <cstdlib>
#include <initializer_list>
#include <new>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

static int liveBlocks;
void* operator new(std::size_t bytes)
{
    void* block = std::malloc(bytes ? bytes : 1);
    if (!block)
        throw std::bad_alloc();
    ++liveBlocks;
    return block;
}

void operator delete(void* block) noexcept
{
    if (block) {
        --liveBlocks;
        std::free(block);
    }
}

static void CheckRegistration(bool print)
{
    for (int i = 0; i < 27; ++i) {
        auto* action = DAT_011f1420[i];
        CHECK(action && action->eType == i);
        float cost = action->GetCost_00979e40(nullptr, 0);
        unsigned bits;
        std::memcpy(&bits, &cost, sizeof(bits));
        if (print)
            std::printf("%d %s %08x %u\n", i, action->GetCombatActionName(), bits, action->iFlags);
    }
    const std::initializer_list<int> expected[20] = {
        {0,1,2,3,4,6,7,8}, {9,10,11,12,13}, {}, {17,18}, {}, {24,26}, {19,20,26},
        {}, {}, {5}, {14,15}, {14,15}, {}, {22}, {16}, {21}, {23}, {25}, {}, {}
    };
    for (int state = 0; state < 20; ++state) {
        auto* node = CombatAction_GetActionsForTargetState(state);
        for (int type : expected[state]) {
            CHECK(node && node->m_item == DAT_011f1420[type]);
            node = node->m_pkNext;
        }
        CHECK(!node);
    }
    CHECK(!CombatAction_GetActionsForTargetState(-1));
    CHECK(!CombatAction_GetActionsForTargetState(20));
}

static void CheckState()
{
    CombatAction action(CombatAction::COMBAT_ACTION_MOVE);
    action.AddActionWorldState(3, 5);
    action.AddActionWorldState(3, 6);
    action.AddActionWorldState(7, 8);
    int value = -1;
    CHECK(action.HasRequirement(3, &value) && value == 5);
    action.RemoveActionWorldStateByOwner(3);
    CHECK(action.HasRequirement(3, &value) && value == 6);
    action.RemoveActionWorldStateByOwner(7);
    CHECK(!action.HasRequirement(7, &value));
    CombatWorldStateArray states{};
    states.CombatWorldStateArray_ApplyWorldState(1, 31);
    action.AddFirstSoundEntry(1, -1);
    CHECK(action.CombatAction::CanExecute(nullptr, &states, 31));
    CHECK(!action.CombatAction::CanExecute(nullptr, &states, 30));
    CHECK(states.CombatWorldStateArray_IsTrue(3, 0));
    CHECK(!states.CombatWorldStateArray_IsTrue(20, 0));
}

#include "CombatGoal.h"
#include <typeinfo>

extern CombatGoal* DAT_011f17a0[CombatGoal::COMBAT_GOAL_COUNT];
void InitCombatGoalTable();
void CombatGoal_DestroyGlobalCombatGoals();

static void CheckGoals()
{
    const int baseline = liveBlocks;
    // First condition, required result, and strategy in PC switch order.
    struct Row { int condition, value, result, expected; unsigned assignment; };
    constexpr Row rows[] = {
        {2,16,1,16,0}, {22,-65513,16,-65513,0}, {15,1,15,0,0}, {14,1,14,0,0},
        {22,-65514,13,-65514,0}, {2,7,1,7,0}, {2,8,1,8,0}, {2,9,1,9,0},
        {19,4,1,6,4}, {19,3,17,15,3}, {19,2,1,5,2}, {19,1,1,4,1},
        {18,16,3,0,0}, {3,0,9,1,0}, {3,0,0,1,0}, {3,0,17,60,0}
    };
    for (int iteration = 0; iteration < 2; ++iteration) {
        InitCombatGoalTable();
        for (int i = 0; i < CombatGoal::COMBAT_GOAL_COUNT; ++i) {
            auto* goal = DAT_011f17a0[i];
            CHECK(goal && goal->eType == i);
            const auto& row = rows[i];
            CHECK(goal->iGroupStrategyAssignment == row.assignment);
            auto* first = goal->ActivationConditions.item;
            CHECK(first && first->index == row.condition && first->value == row.value);
            auto* result = goal->GoalStates.item;
            CHECK(result && result->index == row.result && result->value == row.expected);
            CHECK(!goal->GoalStates.next);
            CombatWorldStateArray states;
            for (auto* n = &goal->ActivationConditions; n; n = n->next) {
                CHECK(n->item);
                if (n->item->index == 22)
                    states.SetItem(n->item->value, 17);
                else
                    states.CombatWorldStateArray_ApplyWorldState(n->item->index, n->item->value);
            }
            CHECK(goal->IsActive(&states));
            if (iteration == 0)
                std::printf("%d %s\n", i, typeid(*goal).name());
        }
        CombatWorldStateArray values;
        CHECK(!DAT_011f17a0[1]->IsActive(&values));
        CHECK(!DAT_011f17a0[4]->IsActive(&values));
        values.SetItem(-65513, 18);
        CHECK(DAT_011f17a0[1]->IsActive(&values));
        CHECK(!DAT_011f17a0[4]->IsActive(&values));
        values.SetItem(-65514, 17);
        values.SetItem(-65512, 6);
        CHECK(DAT_011f17a0[4]->IsActive(&values));
        values.CombatWorldStateArray_SetValue(15, 1);
        CHECK(!DAT_011f17a0[4]->IsActive(&values));
        values.CombatWorldStateArray_ApplyWorldState(1, 8);
        CHECK(!DAT_011f17a0[2]->IsActive(&values));
        values.CombatWorldStateArray_ApplyWorldState(1, 7);
        CHECK(DAT_011f17a0[2]->IsActive(&values));
        CombatWorldStateArray copy;
        copy.CopyFrom(&values);
        values.CombatWorldStateArray_ClearValues();
        CHECK(values.GetVariable(-65512) == 0 && !DAT_011f17a0[2]->IsActive(&values));
        CHECK(copy.CombatWorldStateArray_GetStateValue(-1, -65514) == 17);
        CHECK(copy.CombatWorldStateArray_GetStateValue(-65513, 0) == 18);
        CHECK(copy.CombatWorldStateArray_GetStateValue(-65512, 0) == 6);
        CHECK(copy.CombatWorldStateArray_GetStateValue(-65511, 0) == -65511);
        CHECK(copy.CombatWorldStateArray_GetStateValue(-1, 123) == 123);
    }
    CombatGoal_DestroyGlobalCombatGoals();
    CombatGoal_DestroyGlobalCombatGoals();
    for (auto* goal : DAT_011f17a0)
        CHECK(!goal);
    CHECK(liveBlocks == baseline);
}

int main()
{
    const int baseline = liveBlocks;
    CheckState();
    CHECK(liveBlocks == baseline);
    for (int iteration = 0; iteration < 2; ++iteration) {
        InitCombatActions();
        CheckRegistration(iteration == 0);
        const int allocated = liveBlocks;
        CHECK(allocated > baseline);
        InitCombatActions();
        CheckRegistration(false);
        CHECK(liveBlocks == allocated);
        auto* move = DAT_011f1420[9];
        char key[] = "combat_action_move";
        CHECK(fnv_0097abd0::CombatAction_SetCombatActionCost(key, 5.0f));
        CHECK(move->GetCost_00979e40(nullptr, 0) == 5.0f);
        CHECK(fnv_0097abd0::CombatAction_SetCombatActionCost(key, 0.0f));
        DestroyCombatActionTables();
        DestroyCombatActionTables();
        for (auto* entry : DAT_011f1420)
            CHECK(!entry);
        for (auto* list : DAT_011f13d0)
            CHECK(!list);
        CHECK(liveBlocks == baseline);
    }
    CheckGoals();
    return 0;
}
