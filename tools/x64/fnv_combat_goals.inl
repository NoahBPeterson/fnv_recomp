// Native owner for 00984ba0, 00984290, 00984a50 and 00984a90.
static_assert(sizeof(CombatGoal) == (sizeof(void*) == 4 ? 28 : 48), "goal layout");
static_assert(sizeof(destroyGoal) / sizeof(*destroyGoal) == CombatGoal::COMBAT_GOAL_COUNT, "goal count");

namespace FnvActions {
void Clear(CombatWorldStateListNode& head);
}

CombatGoal::CombatGoal(COMBAT_GOAL type)
    : ActivationConditions{}, GoalStates{}, eType(type), iGroupStrategyAssignment(0) {}

CombatGoal::~CombatGoal()
{
    FnvActions::Clear(ActivationConditions);
    FnvActions::Clear(GoalStates);
}

// Both slots are shared by all 16 PC tables; the second is 008d0600 (ret 8).
void CombatGoal::vf01(int, int) {}

CombatGoal* DAT_011f17a0[CombatGoal::COMBAT_GOAL_COUNT]{};

void CombatGoal_DestroyGlobalCombatGoals()
{
    for (auto*& goal : DAT_011f17a0) {
        if (goal) {
            destroyGoal[goal->eType](goal);
            goal = nullptr;
        }
    }
}

void InitCombatGoalTable()
{
    CombatGoal_DestroyGlobalCombatGoals();
    try {
        for (int i = 0; i < CombatGoal::COMBAT_GOAL_COUNT; ++i)
            DAT_011f17a0[i] = CombatGoal::CreateCombatGoal(static_cast<CombatGoal::COMBAT_GOAL>(i));
    } catch (...) {
        CombatGoal_DestroyGlobalCombatGoals();
        throw;
    }
}
