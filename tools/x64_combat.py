"""Restore the PC combat singleton and its four distinct maps in native builds."""
import re


def _replace_body(source, signature, replacement=''):
    start = source.index(signature)
    end = source.index('\n}', start) + 2
    return source[:start] + replacement + source[end:]


def port_combat(source, path):
    if path == 'include/ActorCombatGroup.h':
        # PC 00985d10: slot zero, then the ID passed to the constructor.
        return source.replace('    int pad;', '    unsigned slot;\n    unsigned id;')
    if path == 'include/CombatManager.h':
        return source.replace('    void ResetFormData();', '''    CombatManager();
    void UpdateMainThread(bool);
    void ResetFormData();''')
    if path == 'include/CombatThreatMap.h':
        # 00991080 constructs CombatManager. The real 009a4fb0 map has
        # only an eight-byte lock after its hash-table base.
        source = source.replace('__declspec(novtable) CombatThreatMap', 'CombatThreatMap')
        a = source.index('    class ThreatPair')
        b = source.index('    CombatThreatMap();', a)
        source = source[:a] + '    ReadWriteLock Lock;\n' + source[b:]
        return (source.replace('    void InitThreatObjects();', '    void UpdateThreats(float now);')
                .replace('    void ClearAndDestroy(int);', '')
                .replace('    void ResetThreatObjects(int);', ''))
    if path == 'include/CombatTargetMap.h':
        return source.replace('    void CombatThreatMap_UpdateThreats();',
                              '    CombatTargetMap();\n    ~CombatTargetMap() override;')
    if path == 'include/CombatCoverMap.h':
        return ('#include "NiPointer.h"\nclass NiAVObject;\n' +
                source.replace('CoverMapPointer<CoverMapOwnerEx> spCoverSearchDebugGeometry;',
                               'NiPointer<NiAVObject> spCoverSearchDebugGeometry;')
                      .replace('    ~CombatCoverMap();', '    CombatCoverMap();\n    ~CombatCoverMap();'))
    if path == 'src/staging/blk_00960000_od.cpp':
        # 0096afc0 used a fixed four-byte stride. Native NiTMallocInterface
        # allocates by sizeof(T) and is paired with the same native Free.
        return _replace_body(source, 'template <>\nActorCombatGroup** NiTMallocInterface<ActorCombatGroup*>::Allocate(')
    if path == 'src/staging/blk_008c0000_od.cpp':
        owner = 'template <>\nBSSimpleArray<Actor*, 1024>::'
        source = source.replace(owner + '~BSSimpleArray();', '')
        source = _replace_body(source, owner + 'BSSimpleArray()')
        return _replace_body(source, owner + '~BSSimpleArray()')
    if path == 'src/staging/blk_00980000_od.cpp':
        source = _replace_body(source, 'void __thiscall CombatThreatMap::ResetThreatObjects(int)')
        a = source.index('struct ThreatObjA\n')
        b = source.index('struct CM993Key\n', a)
        source = source[:a] + source[b:]
        source, count = re.subn(r'(?ms)^template <>\nNiTMap(?:Base)?<[^\n]+ReservedCoverLocation[^\n]+\n\{.*?^\}', '', source)
        if count != 4:
            raise ValueError('Expected four original cover map specializations')
        a = source.index('    FUN_00991050_class* tmp =')
        b = source.index('\n}', a)
        return '#include "fnv_combat_api.h"\n' + source[:a] + '    ::FnvCombat::DestroyManager();' + source[b:]
    if path == 'src/fallout/ai/combat/combatcovermap.cpp':
        return source.replace('    FUN_00983130();', '    this->~CombatCoverMap();', 1)
    if path == 'src/fallout/ai/combat/combatthreatmap.cpp':
        return _replace_body(source, 'LocalCombatThreatMap::LocalCombatThreatMap()')
    if path == 'src/fallout/misc/saveload/bgssaveloadchangesmap.cpp':
        return _replace_body(source, 'BSSimpleArray<Actor*, 1024>* CombatTargetMap::GetTargetsForActor(')
    if path == 'src/fallout/ai/combat/combattargetmap.cpp':
        source = _replace_body(source, 'void CombatTargetMap::CombatThreatMap_UpdateThreats()')
        return '#include "fnv_combat_game.inl"\n' + source
    if path == 'src/fallout/misc/saveload/bgssaveloadglobaldata.cpp':
        return ('#include "fnv_combat_api.h"\n' + source
                .replace('((CombatManager*)BGSSaveLoadGlobalDataWorldspacePtr)->', '::g_011f1958->')
                .replace('::g_011f1958->FUN_00993800(', '::g_011f1958->Revert('))
    if path in ('src/fallout/ai/ailineartaskthreadmanager.cpp', 'src/fallout/misc/main.cpp'):
        if 'ailineartask' in path:
            source = _replace_body(source, 'void FUN_00991500_shell::CombatManager_Update(bool abTimeStopped)')
        else:
            source = source.replace('    CombatManager_Create();', '    ::CombatManager_Create();')
        return ('#include "fnv_combat_api.h"\n' + source
                .replace('reinterpret_cast<FUN_00991500_shell*>(BGSSaveLoadGlobalDataWorldspacePtr)->CombatManager_Update(', '::FnvCombat::Update(')
                .replace('DAT_011f1958->CombatManager_Update(', '::FnvCombat::Update(')
                .replace('CombatManager_UpdateCombatants(BGSSaveLoadGlobalDataWorldspacePtr);', '::FnvCombat::UpdateCombatants();')
                .replace('BGSSaveLoadGlobalDataWorldspacePtr->CombatManager_UpdateMainThread(', '::FnvCombat::UpdateMainThread('))
    if path == 'src/fallout/ai/combat/combatgroup.cpp':
        source = ('#include "fnv_combat_api.h"\n' + source
                  .replace('DAT_011f1958->', '::g_011f1958->')
                  .replace('g_011f1958->SwapAndDispatch(this, actor);',
                           '::g_011f1958->NotifyCombatGroupRemovedTarget(reinterpret_cast<ActorCombatGroup*>(this), static_cast<Actor*>(actor));')
                  .replace('reinterpret_cast<FUN_009926e0_shell*>(BGSSaveLoadGlobalDataWorldspacePtr)\n'
                           '        ->CombatManager_NotifyCombatGroupRemovedTarget(this, *reinterpret_cast<void**>(v));',
                           '::g_011f1958->NotifyCombatGroupRemovedTarget(reinterpret_cast<ActorCombatGroup*>(this), *reinterpret_cast<Actor**>(v));')
                  .replace('((S00992700*)BGSSaveLoadGlobalDataWorldspacePtr)->CombatManager_NotifyCombatGroupAddedMember(this, apActor);',
                           '::g_011f1958->AddCombatGroupMember(reinterpret_cast<ActorCombatGroup*>(this), reinterpret_cast<Actor*>(apActor));'))
        return source + '''
namespace FnvCombat {
void DestroyGroup(ActorCombatGroup* group, bool reset)
{
    if (reset)
        reinterpret_cast<FUN_00986b70_shell*>(group)->CombatGroup_StopCombat();
    delete group;
}
void UpdateGroup(ActorCombatGroup* group)
{
    if (group->CombatGroup_GetMemberCount())
        reinterpret_cast<FUN_00986150_shell*>(group)->CombatGroup_Update();
}
}
'''
    if path == 'src/fallout/ai/combat/combatmanager.cpp':
        # Replace integer address wrappers at 009926c0..00992700 and
        # 009929e0..00992b00. The map implementations now have one owner.
        # 00993a00 and 00993a80 are the same map operations used by
        # target notifications. Do not emit a second explicit specialization.
        a = source.index('template <>\nbool NiTMapBase<DFALL<NiTMapItem<Actor*, unsigned __int64>')
        b = source.index(' const;', a) + len(' const;')
        source = source[:a] + source[b:]
        a = source.index('// The actor-to-group mask map uses the Gamebryo map layout:')
        b = source.index('struct CombatMap\n', a)
        source = source[:a] + source[b:]
        a = source.index('struct CombatBox\n')
        b = source.index('struct CombatFlagHolder\n', a)
        source = source[:a] + source[b:]
        a = source.index('struct CombatOwner\n')
        b = source.index('// @fnv 0x009931a0', a)
        source = source[:a] + source[b:]
        source = (source.replace('CombatMapOwner::CombatManager_RemoveLocalActor((unsigned int)pActor);',
                                 'reinterpret_cast<CombatManager*>(this)->RemoveLocalActor(reinterpret_cast<Actor*>(pActor));')
                  .replace('CombatManager_AddLocalActor((unsigned int)apSpectator);',
                           'reinterpret_cast<CombatManager*>(this)->AddLocalActor(apSpectator);')
                  .replace('    void* h = map->GetFirstPos();',
                           '    auto* local = reinterpret_cast<CombatManager*>(this)->pLocalActorTargetingMap;\n'
                           '    void* h = local->GetFirstPos();')
                  .replace('map->GetNext(h, reinterpret_cast<Actor*&>(F), I);', 'local->GetNext(h, F, I);')
                  .replace('1ui64 << reinterpret_cast<unsigned int (__thiscall*)(ActorCombatGroup*)>(&ActorCombatGroup_GetIndex)(d)',
                           'd->slot < 64 ? (1ui64 << d->slot) : 0'))
        source = source.replace('if (BGSSaveLoadGlobalDataWorldspacePtr)', 'if (::g_011f1958)')
        source = source.replace('BGSSaveLoadGlobalDataWorldspacePtr = reinterpret_cast<TESWorldSpace*>(new CombatThreatMap());',
                                '::g_011f1958 = new CombatManager();')
        source = source.replace('void FUN_00991dc0_shell::CombatManager_UpdateCombatants()', 'void CombatManager::UpdateCombatants()')
        source = source.replace('((NiTPrimitiveArray<ActorCombatGroup*>*)this)->', 'CombatGroups.')
        source = source.replace('struct FUN_009932d0_shell\n', 'struct FUN_009932d0_shell : CombatManager\n')
        source = (source.replace('(char*)this + 0x34', '&iNextGroupID')
                  .replace('((S009a59e0*)*(void**)((char*)this + 0x14))->', 'pThreatMap->')
                  .replace('((CMView*)this)->m_pThreatMap', 'reinterpret_cast<ThreatShim*>(pThreatMap)')
                  .replace('((CMView*)this)\n            ->m_pActorCombatGroupMap->', 'pLocalActorTargetingMap->')
                  .replace('((S009a5f90*)((char*)this + 0x20))->', 'fCombatMusicStartedTimeStamp.')
                  .replace('((StampShim*)((char*)this + 0x20))->FUN_009a5ff0', 'fCombatMusicStartedTimeStamp.LoadGame')
                  .replace('reinterpret_cast<TimeoutTimer*>((char*)this + 0x24)->', 'CombatMusicStopTimer.')
                  .replace('reinterpret_cast<TimeoutTimer*>((char*)this + 0x2c)->', 'CombatMusicUpdateTimer.'))
        source = source.replace('void FUN_00991600_shell::CombatManager_UpdateMainThread(bool abTimeStopped)',
                                '} // namespace fnv_00991600\nvoid CombatManager::UpdateMainThread(bool abTimeStopped)')
        source = source.replace('}  // namespace fnv_00991600', '', 1)
        source = source.replace('reinterpret_cast<bool (__thiscall*)(ActorCombatGroup*)>(&ActorCombatGroup_FUN_00986c40)(pgroup)',
                                '!pgroup->CombatGroup_GetMemberCount()')
        source = source.replace('NiTArray_char_NiTMallocInterface_char_GetEffectiveSize(this)', 'CombatGroups.GetEffectiveSize()')
        source = source.replace('((FUN_00991770_obj*)this)->CombatManager_UpdateDebugGeometry();',
                                'reinterpret_cast<fnv_00991600::FUN_00991770_obj*>(this)->CombatManager_UpdateDebugGeometry();')
        source = source.replace('(*(NiTMap<Actor*, unsigned __int64>**)((char*)this + 0x10))',
                                'reinterpret_cast<CombatManager*>(this)->pLocalActorTargetingMap')
        return '#include "fnv_combat_api.h"\n' + source
    return source
