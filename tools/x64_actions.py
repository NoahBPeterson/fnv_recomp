"""Native Windows overlay for the combat action owner and five PC dispatch slots."""
import re

# Base vtable 0108cab8; derived tables 0108cb50..0108cdd4. The matching
# sources put some shared implementations on a single sibling subclass.
# Give those bodies a common receiver, never cast between sibling types.
SLOTS = (
    ('bool', 'CanExecute', 'CombatController* c, CombatWorldStateArray* s, int value', 'c, s, value'),
    ('void', 'ExecuteAction', 'CombatController* c, int value', 'c, value'),
    ('bool', 'IsActionValid', 'CombatController* c, int value', 'c, value'),
    ('float', 'GetCost', 'CombatController* c, int value', 'c, value'),
    ('void', 'DescribeAction', 'char* text, unsigned capacity, int value', 'text, capacity, value'),
)
# PC address, slot, reconstructed method, classes using it.
MOVE = 'Move MoveAndSwitchToMelee MoveAndAttackRanged MoveAndAttackRangedExplosive MoveAndAttackGrenade'
SHARED = (
    ('97b170', 1, 'CombatActionAttackRanged_AddProcedureToController', 'AttackRanged AttackRangedExplosive'),
    ('97af70', 1, 'Execute_0097af70', 'AttackRangedFromCover AttackRangedExplosiveFromCover'),
    ('97b240', 3, 'GetCost_0097b240', 'AttackRangedExplosive AttackRangedExplosiveFromCover'),
    ('97b410', 1, 'AddProcedureToController', 'AttackMelee AttackHandToHand'),
    ('97bb90', 3, 'CombatActionAttackGrenade_GetCost', 'AttackGrenade AttackGrenadeFromCover'),
    ('97c490', 0, 'CombatActionMove_CanExecute', MOVE),
    ('97bc80', 2, 'CheckIdentical', MOVE),
    ('97bcc0', 3, 'GetCost_0097bcc0', 'Move MoveAndSwitchToMelee'),
    ('97c520', 4, 'CombatActionActivateCombatItem_GetDebugText', MOVE + ' ActivateCombatItem UseCombatItem'),
    ('97c280', 1, 'AddProcedureToController_0097c280', 'MoveAndAttackRanged MoveAndAttackRangedExplosive'),
    ('97c790', 1, 'AddProcedureToController_0097c790', 'DrawWeapon SwitchWeapon'),
    ('97c990', 4, 'GetDebugText_0097c990', 'DrawWeapon SwitchWeapon'),
)

UNIQUE = {
    'AttackRanged': {3: 'GetCost_0097ae00'},
    'AttackRangedFromCover': {3: 'GetCost_0097b070'},
    'AttackMelee': {3: 'GetCost_0097b4a0'},
    'AttackHandToHand': {3: 'GetCost_0097b5a0'},
    'AttackGrenade': {1: 'Execute_0097b6d0'},
    'AttackGrenadeFlushTarget': {0: 'CanExecute_0097b840', 1: 'Execute_0097b880', 3: 'GetCost_0097b980'},
    'AttackGrenadeFromCover': {1: 'Execute_0097bab0'},
    'Move': {1: 'Execute_0097bca0'},
    'MoveAndSwitchToMelee': {1: 'Execute_0097c090'},
    'MoveAndAttackRanged': {3: 'GetCost_0097c310'},
    'MoveAndAttackRangedExplosive': {3: 'GetCost_0097c4d0'},
    'MoveAndAttackGrenade': {1: 'Execute_0097c620', 3: 'GetCost_0097c6b0'},
    'SwitchWeapon': {3: 'GetCost_0097c8e0'},
    'Search': {1: 'Execute_0097caf0'},
    'IgnoreBlockedTarget': {1: 'Execute_0097ccf0'},
    'Flee': {1: 'Execute_0097cdb0'},
    'ActivateCombatItem': {1: 'Execute_0097cf10'},
    'UseCombatItem': {1: 'Execute_0097d060'},
    'Hide': {1: 'Execute_0097d2d0', 4: 'GetDebugText_0097d370'},
}


def action_header(source, name):
    if not name:
        a = source.index('    virtual void vfn_0();')
        b = source.index('    static CombatAction* CreateCombatAction', a)
        declarations = ''.join(f'    virtual {ret} {method}({args});\n'
                               for ret, method, args, _ in SLOTS)
        for va, slot, _, _ in SHARED:
            ret, _, args, _ = SLOTS[slot]
            declarations += f'    {ret} Shared_{va}({args});\n'
        source = source[:a] + declarations + '\n' + source[b:]
        return (source.replace('    static CombatAction* __cdecl CreateCombatAction(int aeCombatAction);', '')
                .replace('    bool CanExecute(CombatController* apCombatController, CombatWorldStateArray* apWorldStateArray, int aiActionValue);', '')
                .replace('    void HasRequirement(int aiArg1, int aiArg2);', '')
                .replace('    void FUN_00979c80();', ''))
    overrides = dict(UNIQUE.get(name, {}))
    for va, slot, old, classes in SHARED:
        source = re.sub(r'(?m)^    (?:bool|void|float) ' + old + r'\([^;\n]+\);\n', '', source)
        if name in classes.split():
            overrides[slot] = 'Shared_' + va
    source = source.replace('    virtual void vfn_0();', '').replace('    void FUN_0097c470();', '')
    if not overrides:
        return source
    declarations = []
    for slot, call in sorted(overrides.items()):
        ret, method, args, values = SLOTS[slot]
        declarations.append(f'    {ret} {method}({args}) override {{ return {call}({values}); }}')
    a = source.rindex('};')
    return source[:a] + '\n'.join(declarations) + '\n' + source[a:]


def cut(source, start, end):
    pos = source.index(start)
    return source[:pos] + source[source.index(end, pos):]


def drop(source, signature):
    pos = source.index(signature)
    return source[:pos] + source[source.index('\n}', pos) + 2:]


def port_actions(source, path):
    if path.startswith('include/CombatAction') and path.endswith('.h'):
        source = (source.replace('struct CombatWorldStateArray;', 'class CombatWorldStateArray;')
                  .replace('struct CombatController;', 'class CombatController;'))
        return action_header(source, path[len('include/CombatAction'):-2])
    if path == 'include/CombatController.h':
        return source.replace('    int pCombatPlannerData;', '    void* pCombatPlannerData;')
    if path == 'include/CombatWorldStateListNode.h':
        return (source.replace('class UnsignedIdHandle;', 'struct FnvActionState { int index, value; };')
                .replace('    UnsignedIdHandle* item;', '    FnvActionState* item;'))
    if path == 'src/fallout/ai/combat/combatworldstate.cpp':
        source = drop(source, 'CombatWorldStateListNode* CombatWorldStateListNode::GetNext()')
        return source.replace('    return DAT_011f13d0[index];',
                              '    return static_cast<unsigned>(index) < 20 ? DAT_011f13d0[index] : nullptr;')
    if path == 'src/staging/blk_00960000_od.cpp':
        source = cut(source, 'extern BSSimpleList<CombatAction*>* DAT_011f13d0;', 'void __cdecl Deallocate(void*);')
        source = drop(source, 'FUN_00979c80::~FUN_00979c80()')
        source = cut(source, 'class B97AA40CombatAction\n', '// CombatPlanner stand-in:')
        return source.replace('((FUN_00979c80_Class*)this)->FUN_00979c80();',
                              'reinterpret_cast<CombatAction*>(this)->~CombatAction();')
    if path == 'src/fallout/ai/combat/combataction.cpp':
        source = source[:source.index('extern int DAT_0108cab8;')]
        a = source.index('struct CombatActionEntry\n')
        b = source.index('struct CombatController;\nstruct IMH', a)
        source = source[:a] + '#include "fnv_combat_actions.inl"\n\n' + source[b:]
        return '#include <cstdio>\n' + source.replace('Warning("COMBAT: Could not create combat action of type %i", aeCombatAction);',
                              'std::fprintf(stderr, "COMBAT: Could not create combat action of type %i\\n", int(aeCombatAction));')
    if path == 'src/fallout/ai/combat/combatstate.cpp':
        # 0097beb0 forwards the result of 0099ac20 in AL. 00586150
        # returns the CombatState pointer, not a controller-sized integer.
        a = source.index('void CombatController_FindCombatLocation(IMH*')
        b = source.index('\n}', a) + 2
        return source[:a] + '''class CombatWorldStateArray;
bool CombatController_FindCombatLocation(CombatController* c, CombatWorldStateArray*, int index)
{
    return c->combat->FindCombatLocation_0099ac20(index);
}''' + source[b:]
    if path == 'src/fallout/ai/combat/combatactions.cpp':
        source = source.replace('static_cast<Tile*>(static_cast<CombatControllerAccess*>(apCombatController)->GetCombatState(0xb))->FindCombatLocation_0099ac20()',
                                'apCombatController->combat->FindCombatLocation_0099ac20(0xb)')
        source = re.sub(r'static_cast<CombatControllerAccess\*>\((apCombatController|controller)\)->GetCombatState\(\)', r'\1->combat', source)
        source = re.sub(r'fnv_00(?:97bca0|97c280|97c620)::CombatActionMove_StartMovementProcedure\(',
                        'fnv_0097bed0::CombatActionMove_StartMovementProcedure(', source)
        source = source.replace('namespace fnv_0097bca0 {', 'namespace fnv_0097bed0 {', 1)
        source = drop(source, 'void CombatActionMoveAndAttackRangedExplosive::FUN_0097c470()')
        for va, _, old, _ in SHARED:
            source, count = re.subn(r'(?m)^(bool|float|void) CombatAction\w+::' + old + r'\(',
                                    r'\1 CombatAction::Shared_' + va + '(', source)
            if count != 1:
                raise ValueError('Missing shared action method: ' + old)
        source = source.replace('if (!CanExecute(', 'if (!CombatAction::CanExecute(')
        source = source.replace('int _sprintf_s(char*, unsigned int, const char*, ...);', '')
        source = source.replace('int __cdecl _sprintf_s(char*, unsigned int, const char*, ...);', '')
        source = re.sub(r'(?<!\w)_sprintf_s\(', 'sprintf_s(', source)
        source = re.sub(r'fnv_00[0-9a-f]+::GetWeaponDPSDeficit\(', '::GetWeaponDPSDeficit(', source)
        return '#include <cstdio>\n' + source
    return source
