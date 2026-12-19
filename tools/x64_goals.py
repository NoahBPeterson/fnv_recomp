"""Join PC goal constructors, the registry and the shared fixed-width world state."""
import re

# 00984490 switches via 00984a10. Constructor order in combatgoal.cpp is
# different from both the switch block order and the enum order.
GOALS = (
    ('StayInCombatArea', '00985390'), ('UseCombatItem', '00984e60'),
    ('Flee', '00984d40'), ('AvoidThreats', '00984cb0'),
    ('ActivateCombatItem', '00984dd0'), ('ReachDestination', '00985080'),
    ('Guard', '00985180'), ('Cluster', '00985200'),
    ('Advance', '00985100'), ('Ambush', '00985000'),
    ('FallBack', '00984f80'), ('Flank', '00984ee0'),
    ('FindTarget', '00984c20'), ('FlushTarget', '00985300'),
    ('KillTarget', '00984b20'), ('HideFromTarget', '00985280'),
)


def remove_span(source, start, end):
    a = source.index(start)
    return source[:a] + source[source.index(end, a):]


def native_factory(source):
    parts = ['#include <cstdio>', source[:source.index('extern int DAT_0108d47c;')].replace(
        'Warning("COMBAT: Could not create combat goal of type %i", aeCombatGoal);',
        'std::fprintf(stderr, "COMBAT: Could not create combat goal of type %i\\n", int(aeCombatGoal));')]
    destroyers = []
    for name, address in GOALS:
        cls = 'CombatGoal' + name
        pos = source.index('FUN_' + address + '::FUN_' + address + '(')
        start = source.index('\n{', pos)
        body = source[start:source.index('\n}', start) + 2]
        body = re.sub(r'\n    m_ppVirtualMethodTable = [^;]+;', '', body)
        body = body.replace('((ol4_00985000::CGBase*)this)->', '')
        body = body.replace('FUN_0097ade0(', 'ActivationConditions.CombatWorldStateList_AddWorldState(')
        body = body.replace('FUN_00984390(', 'GoalStates.CombatWorldStateList_AddWorldState(')
        body = body.replace('0xffff0016', '-65514').replace('0xffff0017', '-65513')
        body = re.sub(r'SetProcedureType\((\d+)\);', r'iGroupStrategyAssignment = \1;', body)
        parts.append(f'// PC {address}\n{cls}::{cls}(COMBAT_GOAL type) : CombatGoal(type)' + body)
        destroyers.append('    DeleteGoal<' + cls + '>,')
    parts.append('namespace {\ntemplate<class T> void DeleteGoal(CombatGoal* p) { delete static_cast<T*>(p); }\n'
                 'void (*const destroyGoal[])(CombatGoal*) = {\n' + '\n'.join(destroyers) + '\n};\n}')
    parts.append('#include "fnv_combat_goals.inl"')
    return '\n'.join(parts) + '\n'


def port_goals(source, path):
    if path == 'include/CombatWorldStateArray.h':
        return '#pragma once\n#include "fnv_combat_world_state.h"\n'
    if path == 'include/CombatGoal.h':
        source = remove_span(source, 'class CombatStateValues;', '// pdb: class CombatGoal,')
        start = source.index('    virtual bool vf00(')
        end = source.index('    static CombatGoal* CreateCombatGoal(')
        return ('#include "CombatWorldStateArray.h"\n' + source[:start] + '''
    virtual bool IsActive(CombatWorldStateArray* states);
    virtual void vf01(int, int);
    CombatGoal(COMBAT_GOAL type);
    ~CombatGoal();

''' + source[end:])
    if path == 'src/fallout/ai/combat/combatgoal.cpp':
        return native_factory(source)
    if path == 'src/fallout/ai/combat/combatgoal_decl_variant.cpp':
        # 009843b0 reads a list of (state, value), not pointer-valued handles.
        return '''#include "../../../../include/CombatGoal.h"

bool CombatGoal::IsActive(CombatWorldStateArray* states)
{
    for (auto* node = &ActivationConditions; node && node->item; node = node->next) {
        const auto& pair = *node->item;
        if (pair.index == 21 || pair.index == 22) {
            const bool present = states->GetVariable(pair.value) != 0;
            if (present != (pair.index == 22))
                return false;
        } else if (!states->CombatWorldStateArray_IsTrue(pair.index, pair.value)) {
            return false;
        }
    }
    return true;
}
'''
    if path == 'src/fallout/ai/combat/combatworldstate.cpp':
        source = remove_span(source, 'struct FUN_009aad00Class', 'struct FUN_009aad40_shell')
        source = remove_span(source, 'void* __cdecl __memcpy(', 'namespace fnv_009aa4e0 {')
        return remove_span(source.replace('struct WorldStateManager\n{',
                                          'struct WorldStateManager : CombatWorldStateArray\n{'),
                           '    void CombatWorldStateArray_ClearValues();', '    void __thiscall CombatWorldStateArray_Update(')
    if path == 'src/staging/blk_00980000_od.cpp':
        source = source.replace('struct CombatGoal;', 'class CombatGoal;')
        source = source.replace('    return DAT_011f17a0[index];',
                                '    return unsigned(index) < 16 ? DAT_011f17a0[index] : nullptr;')
        source = remove_span(source, '// A /Od __thiscall member of the goal-table class:', '// @fnv 0x00994830')
        source = source.replace('return code >= -65514 && code < -65511;',
                                'return CombatWorldStateArray::IsVariable(code);')
        return remove_span(source, 'struct CombatOwnedList :', 'struct GroupReset_98afb0 :')
    if path == 'src/staging/blk_009a0000_od.cpp':
        source = remove_span(source, 'struct FUN_009aa470_Class', '// @fnv 0x009aa490')
        source = remove_span(source, 'struct DummyFontManager\n', 'struct FourDimensionalVector\n')
        source = remove_span(source, 'struct FUN_009aadc0_cls', 'class PathingSolution9AB;')
        return remove_span(source, 'struct CombatWorldStateArrayValues :', '#pragma pack(pop)')
    return source
