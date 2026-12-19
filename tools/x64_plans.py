"""Keep plan steps, goals and group assignments pointer-sized in native builds."""
from x64_goals import remove_span

AI = 'src/fallout/ai/combat/'


def port_plans(source, path):
    if path == AI + 'combatworldstate.cpp':
        source = source.replace('    void* FUN_0045cd60();\n    int CombatGroup_GetMemberGroupStrategyAssignment(Actor*);\n', '')
        source = source.replace('''    State* stateB = apCombatController->CombatController_GetCombatState();
    Actor* actor15 = apCombatController->GetFieldBC();
    Actor* target9 = apCombatController->CombatController_GetTarget();''', '''    auto* controller = reinterpret_cast<::CombatController*>(apCombatController);
    auto* stateB = reinterpret_cast<State*>(controller->combat);
    auto* actor15 = controller->m_pkAttacker;
    auto* target9 = controller->pTarget;''')
        source = source.replace('Caster* local4 = apCombatController->FUN_004fb070();',
                                'auto* local4 = reinterpret_cast<Caster*>(controller->m_pCombatData);')
        source = source.replace('''    void* magicTarget3 = local4->FUN_0045cd60();
    if (magicTarget3)
        CombatWorldStateArray_SetValue(19, local4->CombatGroup_GetMemberGroupStrategyAssignment(actor15));''',
                                '''    auto* group = reinterpret_cast<FnvCombat::GroupPrefix*>(controller->m_pCombatData);
    if (group && group->strategy)
        CombatWorldStateArray_SetValue(19, FnvCombat::Assignment(group, actor15));''')
        source = source.replace('if (local4->CombatGroup_IsSearching())', 'if (local4 && local4->CombatGroup_IsSearching())')
        return '#include "CombatController.h"\n#include "fnv_combat_strategy.h"\n' + source
    if path in (AI + 'combatgroup.cpp', AI + 'combatgroup_iso_variant.cpp'):
        # The second variant emits a copy of the lookup; neither member
        # addresses nor controller pointers fit in its signed int return type.
        source = remove_span(source, 'struct FUN_0098a310_shell', 'struct FUN_0098de60_shell')
        source = remove_span(source, 'struct TESAmmoInitCalls\n', 'struct Ref_997440\n')
        source = remove_span(source, 'struct C00986670\n', 'struct FUN_00986b70_shell :')
        if path.endswith('_iso_variant.cpp'):
            source = remove_span(source, 'struct FUN_00986a80_shell :', 'struct FUN_009874b0_shell :')
            start = source.index('// @fnv 0x009865f0')
            return source[:start] + source[source.index('\n}', start) + 2:]
        source = remove_span(source, 'struct FUN_00986a80_shell :', 'namespace fnv_00986aa0 {')
        source = remove_span(source, 'struct S00986a80\n', 'struct S00986aa0\n')
        for call in ('((S00986a80*)this)->CombatGroup_IsMember(apActor)', 'CombatGroup_IsMember(apActor)'):
            source = source.replace('if (' + call + ')',
                                    'if (FnvCombat::FindMember(reinterpret_cast<FnvCombat::GroupPrefix*>(this), reinterpret_cast<Actor*>(apActor)))')
        source = source.replace('CombatGroup_GetCombatMemberForActor(member->actor);',
                                '''reinterpret_cast<MergeMember*>(FnvCombat::FindMember(
                reinterpret_cast<FnvCombat::GroupPrefix*>(this), reinterpret_cast<Actor*>(member->actor)));''')
        return '#include "fnv_combat_strategy.h"\n' + source
    if path == 'src/staging/blk_00980000_od.cpp':
        source = remove_span(source, 'struct FUN_00993d60\n', 'struct GlobalObject_00869f00')
        source = remove_span(source, 'struct FUN_00993f70\n', 'void __cdecl FNV_Warning(const char* message, unsigned int value);')
        source = remove_span(source, 'struct FUN_00993fd0_item\n', 'struct FUN_00994250_shell')
        source = remove_span(source, 'struct Context;\nstruct Action\n', 'struct C9942D0Item')
        source = remove_span(source, 'struct ListItem\n', 'unsigned int CombatPlanNode_HashKey(')
        source = remove_span(source, 'struct FUN_009865f0_shell\n', 'struct FUN_0098ed60_shell\n')
        return source
    if path == 'include/CombatPlan.h':
        source = source.replace('class Effect;', '''class CombatAction;
class CombatGoal;
struct CombatPlanStep {
    CombatAction* action;
    CombatPlanStep* parent;
    unsigned key;
    int value;
};
CombatAction* CombatPlan_GetCombatAction(int index);
CombatGoal* CombatGoal_GetGoal(int index);''')
        source = source.replace('int pPlanSteps;', 'CombatPlanStep** pPlanSteps;')
        source = source.replace('int iLength;', 'unsigned iLength;')
        source = source.replace('int iCurrentAction;', 'unsigned iCurrentAction;')
        source = source.replace('int pGoal;', 'CombatGoal* pGoal;')
        source = source.replace('int pCombatController;', 'CombatController* pCombatController;')
        source = source.replace('    bool __thiscall CombatController_CombatPlanContainsAction(int aiAction);',
                                '''    CombatPlan(const CombatPlan&) = delete;
    CombatPlan& operator=(const CombatPlan&) = delete;
    void AllocateSteps(unsigned count);
    bool ContainsAction(int type) const;''')
        source = source.replace('    void* GetHavokWorldObjectCountInSceneGraph_0084e3a0();', '')
        source = remove_span(source, '    Effect* __thiscall FUN_004fd3e0();', '    void SaveToBuffer(')
        return source.replace('void ReadFromStream(', 'bool ReadFromStream(')
    if path == AI + 'combatutilities.cpp':
        # 009a9a20 keeps the controller returned by the actor. 004fd3e0
        # reads its queued procedure and 009a9f00 writes its angle.
        source = source.replace('include/CombatPlan.h"', 'include/CombatProcedure.h"')
        source = remove_span(source, '// @fnv 0x009a9f00', '// @fnv 0x009a7f80')
        source = remove_span(source, 'struct Effect\n', 'struct Holder\n')
        source = source.replace('    CombatPlan* obj;', '    CombatController* obj;')
        source = source.replace('    FUN_006d5320();\n', '')
        source = source.replace('''        FUN_006d5320 holder[64];
        ourMemset(holder, 0, 0x600);''', '        FUN_006d5320 holder[64]{};')
        source = source.replace('value = FUN_0042f5a0(value, 0x40);',
                                'if (value > _countof(holder)) value = _countof(holder);')
        source = source.replace('''                        CombatPlan* m;
                        m = slot ? (CombatPlan*)slot->GetCombatController() : 0;''',
                                '''                        CombatController* m = slot ? slot->GetCombatController() : nullptr;''')
        source = source.replace('if ((m->FUN_004fd3e0() != 0) && (1 == m->FUN_004fd3e0()->GetType()))',
                                'if (m->m_pkQueuedProcedure && m->m_pkQueuedProcedure->GetType() == 1)')
        return source.replace('.obj->SetFieldE0(f);', '.obj->fCombatPosition = f;')
    if path == 'include/CombatController.h':
        source = source.replace('class CombatPlan;', 'class CombatPlan;\nclass CombatGoal;\nclass CombatAction;')
        source = source.replace('union { BSThread* m_pCombatThread; BSThread* unkA8; };', 'CombatAction* currentAction;')
        return source.replace('int pCurrentGoal;', 'CombatGoal* pCurrentGoal;')
    if path == AI + 'combatmanager.cpp':
        return source.replace('this->unkA8 = 0;\n    this->pCurrentGoal', 'this->currentAction = nullptr;\n    this->pCurrentGoal')
    if path == AI + 'combatplan.cpp':
        return '#include "fnv_combat_plan.inl"\n'
    if path == 'src/fallout/ai/combatcontroller.cpp':
        source = remove_span(source, 'extern int DAT_011f1420[];', 'namespace fnv_00982310 {')
        source = remove_span(source, 'struct UpdatePlan\n', 'struct UpdateGroup\n')
        source = source.replace('    void CombatGroup_NotifyMemberPlanFinished(CombatController*, unsigned int);\n', '')
        source = source.replace('(*reinterpret_cast<UpdatePlan**>(&m_pCombatPlan))', 'm_pCombatPlan')
        source = source.replace('reinterpret_cast<UpdateGroup*>(m_pCombatData)->CombatGroup_NotifyMemberPlanFinished(this, m_pCombatPlan->GetHavokWorldObjectCountInSceneGraph_0084e3a0());',
                                '''if (auto* goal = m_pCombatPlan->pGoal)
                FnvCombat::PlanFinished(reinterpret_cast<FnvCombat::GroupPrefix*>(m_pCombatData),
                                        m_pkAttacker, goal->iGroupStrategyAssignment);''')
        source = source.replace('m_pCombatPlan ? m_pCombatPlan->GetHavokWorldObjectCountInSceneGraph_0084e3a0() : 0;',
                                'm_pCombatPlan ? m_pCombatPlan->pGoal : nullptr;')
        source = source.replace('(*reinterpret_cast<OwnedObject**>(&m_pCombatPlan))', 'm_pCombatPlan')
        source = source.replace('m_pCombatPlan = (UpdatePlan*)search.CreatePlan_0(this, 0);',
                                'm_pCombatPlan = reinterpret_cast<CombatPlan*>(search.CreatePlan_0(this, false));')
        source = source.replace('Owner* ptr = (Owner*)planner.CreatePlan_0(controller, 1);',
                                'auto* ptr = reinterpret_cast<CombatPlan*>(planner.CreatePlan_0(controller, true));')
        source = source.replace('    char cThreadID = (char)(m_pCombatThread ? m_pCombatThread->GetThreadID() : -1);',
                                '    signed char cThreadID = static_cast<signed char>(currentAction ? int(currentAction->eType) : -1);')
        source = source.replace('m_pCombatThread = 0;', 'currentAction = nullptr;')
        source = remove_span(source, 'struct FUN_00993d60\n', 'struct WorldStand\n')
        source = source.replace('void* __cdecl CombatPlan_GetCombatAction(int);\n', '')
        start = source.index('        (*reinterpret_cast<fnv_00981d00::FUN_00993d60**>')
        end = source.index('    apLoadGameBuffer->ReadTypedData((void*)&unkB0', start)
        source = source[:start] + '''        auto* loaded = new CombatPlan(this);
        if (!loaded->ReadFromStream(apLoadGameBuffer)) {
            delete loaded;
            return;
        }
        m_pCombatPlan = loaded;
        pCurrentGoal = loaded->pGoal;
    }
    signed char actionID = -1;
    apLoadGameBuffer->ReadTypedData(static_cast<void*>(&actionID), 1u);
    currentAction = CombatPlan_GetCombatAction(actionID);
''' + source[end:]
        return '#include "fnv_combat_strategy.h"\n#include "CombatGoal.h"\n#include "CombatAction.h"\n' + source
    return source
