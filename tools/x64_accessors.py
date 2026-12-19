"""Disambiguate PC 009611e0 from the actual calendar method at 00867de0.

The former is a shared x86 read of [this+18h]. There is no corresponding
single offset, width, or even return type across native object layouts.
"""

def port_accessors(source, path):
    if not path.endswith('.cpp'):
        return source
    file = path.rsplit('/', 1)[-1]
    if file in ('bgshunger.cpp', 'bgssleepdeprevation.cpp'):
        field = 'm_uiStageLevel' if file == 'bgshunger.cpp' else 'm_uiSpellValue'
        return source.replace('reinterpret_cast<Calendar*>(stage)->GetDaysPassed()', 'stage->data.' + field)
    if file == 'statsmenu.cpp':
        return source.replace('((Calendar*)pstage)->GetDaysPassed()', 'pstage->data.SpellEntryRecord')
    if file == 'tesobjectrefr.cpp':
        return source.replace('(TESForm*)((Calendar*)pzone)->GetDaysPassed()', 'pzone->Data.m_pOwnerForm')
    if file == 'animation.cpp':
        return source.replace('(NiNode*)((Calendar*)apNode)->GetDaysPassed()', 'apNode->m_pkParent')
    if file == 'package.cpp':
        source = source.replace('reinterpret_cast<Calendar*>(this)->GetDaysPassed()',
                                'reinterpret_cast<const TESPackage*>(this)->ePROCEDURE_TYPE')
        return source.replace('GetDaysPassed() ==', 'reinterpret_cast<const TESPackage*>(this)->ePROCEDURE_TYPE ==')
    if file == 'pathingrequest.cpp':
        return source.replace('reinterpret_cast<Calendar*>(package)->GetDaysPassed()', 'package->ePROCEDURE_TYPE')
    if file == 'middlehighprocess.cpp':
        for var in ('pPackage', 'pTargetPackage'):
            source = source.replace('reinterpret_cast<Calendar*>(' + var + ')->GetDaysPassed()',
                                    var + '->ePROCEDURE_TYPE')
        source = source.replace('((Calendar*)pTargetPackage)->GetDaysPassed()', 'pTargetPackage->ePROCEDURE_TYPE')
        return source.replace('pCalendar->GetDaysPassed()',
                              'reinterpret_cast<shared_types::TESPackage*>(pCalendar)->ePROCEDURE_TYPE')
    if file == 'combatgroup.cpp':
        return ('#include "../../../../include/CombatGoal.h"\n' +
                source.replace('apGoal->GetDaysPassed()',
                               'reinterpret_cast<CombatGoal*>(apGoal)->iGroupStrategyAssignment'))
    if file == 'combatcovermap.cpp':
        source = source.replace('((Calendar*)BGSSaveLoadGlobalDataWorldspacePtr)->GetDaysPassed()',
                                '::g_011f1958->pCoverMap')
        source = source.replace('BGSSaveLoadGlobalDataWorldspacePtr->GetDaysPassed()->',
                                'reinterpret_cast<FUN_00983520_obj*>(::g_011f1958->pCoverMap)->')
        return '#include "CombatManager.h"\nextern CombatManager* g_011f1958;\n' + source + '\n#include "fnv_cover_writes.inl"\n'
    if file == 'combatcontroller.cpp':
        first = source.index('bool __fastcall CombatCoverMap_IsCurrentThreadWriting(unsigned int);')
        last = source.index('\n}', source.index('void CombatPlanner::CleanUp_00995830()', first))
        return source[:first] + '''void ReleaseOwnedCoverWrites();

// 00995830. Unlock only this thread's outstanding recursive entries.
void CombatPlanner::CleanUp_00995830()
{
    ReleaseOwnedCoverWrites();''' + source[last:]
    if file == 'muzzleflash.cpp':
        # 009badc0: remove the scene child now or queue a retained reference.
        first = source.index('struct TaskQueueInterface\n')
        source = source[:first] + source[source.index('struct ModelLoader\n', first):]
        first = source.index('struct Flt\n')
        source = source[:first] + source[source.index('struct FUN_009badc0\n', first):]
        first = source.index('    if (*(Flt*)&m_pController')
        last = source.index('    MuzzleFlash_DetachLight();', first)
        return '#include "fnv_native_task_interface.h"\n#include "NiNode.h"\n' + source[:first] + '''    auto* child = static_cast<NiAVObject*>(m_pController.p);
    if (child && child->m_pkParent) {
        if (!IsConditionMet())
            child->m_pkParent->RemoveObject(child);
        else
            TaskQueueInterface::GetInstance()->QueueNodeDetach(child);
    }
    m_pController = nullptr;
''' + source[last:]
    if file == 'telekinesiseffect.cpp':
        first = source.index('// This nullable reference-flags accessor')
        last = source.index('// As above, retain the unsupported getter', first)
        return '#include "bhkRefObject.h"\n#include "hkpUnaryAction.h"\n' + source[:first] + '''
// 0082aee0: the wrapper contains the Havok action; the action holds the entity.
void* NativeUnaryEntity(const void* wrapper)
{
    auto* object = static_cast<const bhkRefObject*>(wrapper);
    if (!object || !object->phkObject)
        return nullptr;
    return static_cast<hkpUnaryAction*>(object->phkObject)->m_entity;
}

void* FUN_0082aeb0_shell::bhkUnaryAction_GethkRigidBody()
{
    return NativeUnaryEntity(this);
}

''' + source[last:]
    if file == 'playercharacter.cpp':
        source = source.replace('static_cast<const GO&>(m_go).operator unsigned int()', 'm_go.p')
        source = source.replace('reinterpret_cast<FUN_0082aee0_shell*>(m_go.p)->bhkUnaryAction_GethkRigidBody()',
                                '::NativeUnaryEntity(m_go.p)')
        return 'void* NativeUnaryEntity(const void* wrapper);\n' + source
    return source
