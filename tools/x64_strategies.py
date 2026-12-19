"""Use the same typed four-strategy registry from startup, scripts and group updates."""
from x64_goals import remove_span

GROUPS = ('FallBack', 'Advance', 'Flank', 'Ambush')
AI = 'src/fallout/ai/combat/'


def strategy_class(name):
    # 009901ca and 009901ec both pass group, then group data. The matching
    # headers reversed the two pointer types for just the first slot.
    if not name:
        return '''#pragma once
namespace FnvCombat { struct GroupPrefix; struct Evaluation; }
class CombatGroupStrategy
{
public:
    virtual bool CanExecute(FnvCombat::GroupPrefix*, FnvCombat::Evaluation*) = 0;
    virtual void Execute(FnvCombat::GroupPrefix*, FnvCombat::Evaluation*) = 0;
    virtual bool Update(FnvCombat::GroupPrefix*) = 0;
    int eType;
protected:
    explicit CombatGroupStrategy(int type) : eType(type) {}
    ~CombatGroupStrategy() = default;
};
'''
    return '''#pragma once
#include "CombatGroupStrategy.h"
class CombatGroupStrategy%s final : public CombatGroupStrategy
{
public:
    CombatGroupStrategy%s() : CombatGroupStrategy(%d) {}
    bool CanExecute(FnvCombat::GroupPrefix*, FnvCombat::Evaluation*) override;
    void Execute(FnvCombat::GroupPrefix*, FnvCombat::Evaluation*) override;
    bool Update(FnvCombat::GroupPrefix*) override;
};
''' % (name, name, GROUPS.index(name))


def port_strategies(source, path):
    if path.startswith('include/CombatGroupStrategy') and path.endswith('.h'):
        name = path[len('include/CombatGroupStrategy'):-2]
        if not name or name in GROUPS:
            return strategy_class(name)
    if path == AI + 'combatgroupstrategy.cpp':
        return '#include "fnv_combat_strategies.inl"\n'
    if path == 'src/staging/blk_00980000_od.cpp':
        # Move the old registry, untyped constructors, selection and group
        # data helpers out together. No integer aliases for native addresses.
        source = remove_span(source, 'extern int DAT_0108d93c;', 'namespace fnv_00990ef0 {')
        source = remove_span(source, 'extern "C" int __cdecl CreateCombatGroupStrategy(', 'struct FUN_00991150_class')
        source = remove_span(source, 'extern int DAT_011a4ed0[];', 'struct CombatGroup_GetCount\n')
        source = remove_span(source, 'struct FUN_009905a0_fields', 'void __cdecl NiFree(void*);')
        source = remove_span(source, 'struct Timer_98d1a0\n', 'struct ClusterVec\n')
        source = remove_span(source, 'struct CombatGroupStrategy0 :', 'class B1150ThreatMapBase')
        return '#include "fnv_combat_strategy_api.h"\n' + source
    if path == AI + 'combatgroup_iso_variant.cpp':
        return remove_span(source, 'extern int DAT_011f18b4[];', 'struct CombatClusterMember')
    if path == AI + 'combatgroup.cpp':
        source = remove_span(source, 'extern int DAT_011f18b4[];', 'struct CombatClusterMember')
        source = remove_span(source, 'struct Owner_9862e0;', 'extern const float DAT_01012054;')
        source = source.replace('    this->CombatGroup_UpdateGroupStrategy();',
                                '    FnvCombat::UpdateStrategy(reinterpret_cast<ActorCombatGroup*>(this));')
        # GroupLoad has a private array view. Its vptr and data pointer widen,
        # but the file stores only a signed byte identifying the strategy.
        source = source.replace('struct ArrMembers\n{\n    int x0, x4, x8, xc;',
                                'struct ArrMembers\n{\n    void* table; void* data; unsigned size, capacity;')
        source = source.replace('    ArrMembers members;\n    int strategy;',
                                '    ArrMembers members;\n    CombatGroupStrategy* strategy;')
        source = source.replace('    char strategyIndex = -1;', '    signed char strategyIndex = -1;')
        source = source.replace('    if (strategyIndex != -1)\n        strategy = CombatGroupStrategies_GetStrategy(strategyIndex);',
                                '    strategy = CombatGroupStrategies_GetStrategy(strategyIndex);')
        source = source.replace('void GroupLoad::CombatGroup_LoadGame(BGSLoadFormBuffer* apLoadGameBuffer)\n{',
                                '''void GroupLoad::CombatGroup_LoadGame(BGSLoadFormBuffer* apLoadGameBuffer)
{
    static_assert(offsetof(GroupLoad, strategy) == offsetof(FnvCombat::GroupPrefix, strategy), "group load strategy");
    static_assert(offsetof(GroupLoad, ref44) == offsetof(FnvCombat::GroupPrefix, lastChosen), "group load clock");''')
        return '#include "fnv_combat_group.h"\n' + source + '\n#include "fnv_combat_strategy_game.inl"\n'
    if path == 'src/fallout_shared/tesscriptfunctions.cpp':
        source = remove_span(source, 'struct CombatStrategy {\n    const char* CombatGroupStrategy_GetName();',
                             'struct StrategyReference :')
        source = source.replace('CombatStrategy* __cdecl CombatGroupStrategy_GetCombatGroupStrategyByName(const char*);', '')
        source = source.replace('ActorCombatGroupApi* group = reinterpret_cast<ActorCombatGroupApi*>(controller->FUN_004fb070());',
                                'ActorCombatGroup* group = controller->m_pCombatData;')
        source = source.replace('if (group->CombatGroup_GetMemberCount() < 2)', 'if (FnvCombat::MemberCount(group) < 2)')
        source = source.replace('CombatStrategy* strategy = CombatGroupStrategy_GetCombatGroupStrategyByName(',
                                'auto* strategy = ::CombatGroupStrategy_GetCombatGroupStrategyByName(')
        source = source.replace('group->CombatGroup_ForceCombatGroupStrategy(', 'FnvCombat::ForceStrategy(group, ')
        source = source.replace('strategy->CombatGroupStrategy_GetName()', 'FnvCombat::StrategyName(strategy)')
        return '#include "fnv_combat_strategy_api.h"\n' + source
    if path == AI + 'combatstate.cpp':
        # Use the constructor's own field definitions. Keep this boundary
        # local until the game's other CombatState owners are unified.
        start = source.index('namespace fnv_00997600 {')
        end = source.index('}  // namespace fnv_00997600', start)
        return source[:end] + '''
static_assert(offsetof(FUN_00997600, f58) == 0x58 && offsetof(FUN_00997600, unk6C) == 0x6c &&
              offsetof(FUN_00997600, b1C8) == 0x1c8, "PC state owner");
}

namespace FnvCombat {
bool ReadStrategyState(const CombatState* state, bool& skip, bool& melee, int& detection)
{
    if (!state)
        return false;
    const auto& data = *reinterpret_cast<const fnv_00997600::FUN_00997600*>(state);
    skip = data.b1C8;
    melee = data.f58 > data.f5C;
    detection = data.unk6C;
    return true;
}
''' + source[end:].replace('}  // namespace fnv_00997600', '} // namespace FnvCombat', 1)
    return source
