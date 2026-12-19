#pragma once

class ActorCombatGroup;
class CombatGroupStrategy;
CombatGroupStrategy* CreateCombatGroupStrategy(unsigned type);
CombatGroupStrategy* CombatGroupStrategies_GetStrategy(int index);
CombatGroupStrategy* CombatGroupStrategy_GetCombatGroupStrategyByName(const char* name);
void CombatGroupStrategy_InitGroupStrategies();
void CombatGroupStrategy_DeleteGroupStrategies();

namespace FnvCombat {
unsigned MemberCount(ActorCombatGroup* group);
void ForceStrategy(ActorCombatGroup* group, CombatGroupStrategy* strategy);
void UpdateStrategy(ActorCombatGroup* group);
const char* StrategyName(const CombatGroupStrategy* strategy);
}
