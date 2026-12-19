"""Port the PC animation preload path; keep the matching recipes independent."""

from x64_startup_tasks import replace_region


def port_animation(source, path):
    if path == 'include/PlayerCharacter.h':
        return source.replace('    enum ModifierGroup', '    void Preload1stPersonAnimsFileList();\n    enum ModifierGroup')
    if path == 'src/fallout/misc/main.cpp':
        # Main_InitTES registers the player as form 0x14 before compiling files
        # (PC 0x0086d268). Never interpret another type as a live player.
        source = source.replace('extern Receiver86* _DAT_011dea3c;\n', '')
        source = source.replace('    void PlayerCharacter_Preload1stPersonAnimsFileList();\n', '')
        source = source.replace('((Receiver86*)_DAT_011dea3c)->PlayerCharacter_Preload1stPersonAnimsFileList();',
                                '''auto* player = dynamic_cast<::PlayerCharacter*>(::TESForm::GetFormByID(0x14));
                if (!player)
                    return 1;
                player->Preload1stPersonAnimsFileList();''')
        return source.replace('reinterpret_cast<const PlayerCharacter*>(_DAT_011dea3c)->pParentCell',
                              'player->pParentCell')
    if path == 'src/fallout/ai/playercharacter.cpp':
        return port_player(source)
    if path == 'src/fallout_shared/animation.cpp':
        source = '#include "fnv_animation_paths.h"\n' + source
        source = replace_region(source, 'extern "C" char* __cdecl strrchr(', 'struct BNLookup')
        return replace_region(source, '    void* pPosVal = m_pObjectList->GetHeadPos();\n    char* pName3 = strrchr(',
                              'struct Group490', r'''    const auto target = FnvStartup::AnimationSectionName(apSeq->GetName(), aeSection);
    if (target.empty())
        return nullptr;
    for (auto pos = m_pObjectList->GetHeadPos(); pos; pos = m_pObjectList->GetNextPos(pos))
    {
        auto* object = m_pObjectList->GetAt(pos);
        const char* path = object ? static_cast<const char*>(object->GetName()) : nullptr;
        const auto* name = path ? std::strrchr(path, '\\') : nullptr;
        if (name && !_stricmp(name, target.c_str()))
            return object;
    }
    return nullptr;
}

''')
    if path == 'src/bscore/bssimplelist.cpp':
        return source.replace('template class BSSimpleList<InventoryStackRecord*>;',
                              'template class BSSimpleList<InventoryStackRecord*>;\n'
                              'template class BSSimpleList<const char*>;')
    if path == 'src/fallout_shared/tesanimgroup.cpp':
        source = replace_region(source, 'const char* __cdecl _strrchr(const char*, int);',
                                '// Stores the NiPoint3 pointed', '#include "fnv_animation_groups.inl"\n\n')
        source = replace_region(source, 'void ParseAnimationGroupFilename(const char* pFilename,', 'struct AnimGroupInfo')
        return source.replace('    ParseAnimationGroupFilename(apModelName,',
                              '    TESAnimGroup::ParseAnimationGroupFilename(apModelName,')
    if path == 'src/fallout_shared/modelloader.cpp':
        source = '#include "fnv_native_animation.h"\n' + source
        source = source.replace('    void QueueFileList(BSSimpleList<const char*>*,',
                                '    BSSimpleList<const char*>* GetModelFileList(const char*, bool, bool, int);\n'
                                '    void QueueFileList(BSSimpleList<const char*>*,')
        source = source.replace('operator delete(locals.deletePointer);', 'delete[] locals.deletePointer;')
        source = source.replace('current = reinterpret_cast<BSSimpleList<const char*>*>(\n'
                                '                reinterpret_cast<BSSimpleList<BGSPerkEntry*>*>(current)->GetNext());',
                                'current = current->GetNext();')
        return replace_region(source, 'namespace fnv_00447330 {', 'struct MeshSource\n',
                              '''BSSimpleList<const char*>* ModelLoader::GetModelFileList(
    const char* model, bool locomotion, bool base, int group)
{
    return FnvStartup::BuildKFFileList(model, locomotion, base, group);
}

// Upcast the queued player where its real inheritance is visible.
void QueuePlayerAnimationFiles(FnvStartup::AnimationFiles* list, IO_TASK_PRIORITY priority,
                               FUN_00441ba0_shell* parent)
{
    g_modelLoader->QueueFileList(list, priority, parent, nullptr);
    delete list;
}

''')
    if path == 'include/TESIdleForm.h':
        return ('#include "fnv_idle_record.h"\n' + source.replace(
            '    TESIdleForm();', '    FnvTES::IdleRecord::Links pendingLinks{};\n    TESIdleForm();'))
    if path == 'src/fallout_shared/tesidleform.cpp':
        return port_idle_form(source)
    if path == 'src/fallout_shared/tesform.cpp':
        # The registered list is now a vector of native pointers.
        return replace_region(source, 'struct FUN_005ffbf0_shell : public IdleAnimationManager',
                              'struct ActiveEffect;')
    if path == 'src/fallout_shared/tesdatahandler.cpp':
        source = '#include "fnv_native_animation.h"\n' + source
        source = source.replace('DAT_011cb6a0->InitializeIdleAnimations();', 'FnvStartup::InitializeLoadedIdles();')
        source = source.replace('xDAT_011cb6a0->DeleteAllOwnedForms();', 'FnvStartup::ClearLoadedIdles(true);')
        return source.replace('xDAT_011cb6a0->ReleaseStorage_00600030();', 'FnvStartup::ClearLoadedIdles(false);')
    if path == 'src/fallout_shared/tesidlemanager.cpp':
        return port_idle(source) + '\n#include "fnv_idle_registration.inl"\n'
    if path == 'src/fallout_shared/tesidlemanager_decls.h':
        # Keep AnimData and the unrelated used-item declarations.
        source = replace_region(source, 'class IdleAnimationDirectoryEntry\n', 'class IdleReplayDelayEntry;',
                                '#include "fnv_idle_manager.h"\n\n')
        source = replace_region(source, '// pdb: class TESIdleManager,', 'extern "C" TESObject*')
        return source[:source.index('extern "C" const char fnv_tesidlemanager_idle_anims')] + '#endif\n'
    return source


def port_player(source):
    source = '#include "fnv_native_animation.h"\n' + source
    source = replace_region(source, 'namespace fnv_0095ee80 {', 'extern SettingT_GameSettingCollection_ g_011d2718;',
                            '''extern Setting g_011cdd78;
void PlayerCharacter::Preload1stPersonAnimsFileList()
{
    FnvStartup::PreloadPlayerAnimations(g_011cdd78.String(), GetModelFilePath());
}

''')
    source = replace_region(source, '    void* localValue0 = g_modelLoader->ModelLoader_BuildKFFileList(',
                            '    animation->FUN_0048ffd0(localValue0,',
                            '''    void* localValue0 = FnvStartup::PlayerAnimationList(
        ::g_011cdd78.String(), GetByteAt7C6() != 0, FUN_0087f4c0() == 1);
''')
    source = source.replace('extern Setting g_011cdd78;\n', '')
    source = source.replace('extern InventoryMenuSetting g_011cdd78;\n', '')
    source = source.replace('g_011cdd78.FUN_00403df0()', '::g_011cdd78.String()')
    source = source.replace('#include "../../../include/Setting.h"',
                            '#include "../../../include/Setting.h"\nextern Setting g_011cdd78;')
    source = replace_region(source, '    PlayerList<const char*>* i = g_modelLoader->ModelLoader_BuildKFFileList(',
                            '    g_modelLoader->ModelLoader_QueueModel_00444040(',
                            '''    auto* i = FnvStartup::PlayerAnimationList(::g_011cdd78.String(), GetByteAt7C6() != 0, GetSex() == 1);
    QueuePlayerAnimationFiles(i, priority, task);
''')
    source = source.replace('struct ActorV_S : TESObjectREFR',
                            'void QueuePlayerAnimationFiles(FnvStartup::AnimationFiles*, IO_TASK_PRIORITY, FUN_00441ba0_shell*);\n'
                            'struct ActorV_S : TESObjectREFR')
    return replace_region(source, '    i = g_modelLoader->ModelLoader_BuildKFFileList(FUN_005715d0()', '\n}',
                          '''    QueuePlayerAnimationFiles(FnvStartup::BuildKFFileList(GetModelFilePath(), true, false, 12),
                              priority, task);''')


def port_idle(source):
    source = source.replace('#include "tesidlemanager_decls.h"',
                            '#include "tesidlemanager_decls.h"\n#include "fnv_idle_manager.inl"')
    source = replace_region(source, '// @fnv 0x006007f0', '// @fnv 0x00600950',
                            r'''void TESIdleManager::GetIdleDirName(const char* path, char* out)
{
    out[0] = 0;
    if (!path)
        return;
    std::string name(path);
    std::replace(name.begin(), name.end(), '/', '\\');
    if (!FnvStartup::ValidMeshPath(name))
        return;
    const auto position = FnvStartup::BsaNormalize(name).find("\\idleanims");
    if (position != std::string::npos)
        name.resize(position + sizeof("\\IdleAnims") - 1);
    else
    {
        const auto folder = Directory(path);
        if (folder.empty())
            return;
        name = folder + "\\IdleAnims";
    }
    if (name.size() < 260)
        std::memcpy(out, name.c_str(), name.size() + 1);
}

void TESIdleManager::InitializeIdleAnimations()
{
    for (size_t i = 0; i < loaded.size(); ++i)
    {
        auto* form = loaded[i];
        if (form && !static_cast<const TESForm&>(*form).GetInitialized())
            form->InitItem();
        else
            loaded[i] = nullptr;
    }
    for (auto*& form : loaded)
        if (form && form->InitParents())
            form = nullptr;
    loaded.erase(std::remove(loaded.begin(), loaded.end(), nullptr), loaded.end());
    bInitialized = true;
}

''')
    source = replace_region(source, '// @fnv 0x005ff950', 'struct FUN_006004f0_shell',
                            '''void __fastcall TESIdleManager_RebuildRootFilenameLists(void* manager)
{
    if (manager)
        static_cast<TESIdleManager*>(manager)->Rebuild();
}

''')
    source = replace_region(source, 'namespace fnv_00600560 {', 'extern int _fnv_tesidlemanager_used_item;')
    source = replace_region(source, 'void _Deallocate(void*);', 'struct FUN_006005c0_shell')
    return source[:source.index('struct S_005fffc0_C')]


def port_idle_form(source):
    source = replace_region(source, '// Scans the form array for this idle', '// @fnv 0x005fedb0',
                            '#include "fnv_idle_form.inl"\n\n')
    source = replace_region(source, '// Reads the idle form', 'template <int N> struct EndianSizeTag')
    source = replace_region(source, 'struct FUN_005ff190_shell', 'struct FUN_005ff260_shell')
    source = replace_region(source, 'struct FUN_005ff4a0_shell', 'struct FUN_00600d90_shell')
    source = replace_region(source, 'struct FUN_005ff4d0_shell', 'unsigned int __cdecl GetRandomNumberInRange')
    source = source[:source.index('// TESConditionInit_tesidleform:')]
    source = replace_region(source, 'struct IdleFormRemovableArray', 'struct IdleBase\n')
    source = source.replace('    const char* extension = strrchr(GetModelFilePath(),',
                            '    const char* model = GetModelFilePath();\n    if (!model) return false;\n'
                            '    const char* extension = strrchr(model,')
    source = source.replace('DAT_011cb6a0->InterfaceManager_GetMagicPageNumber()', 'FnvStartup::IdlesInitialized()')
    source = source.replace('reinterpret_cast<FUN_005ff200_shell*>(this)->IsFlag40Set()', 'IsFlag40Set()')
    source = source.replace('reinterpret_cast<FUN_005ff220_shell*>(this)->SetFlag40(bFlag);',
                            'data.m_ucAnimationGroupSection = (data.m_ucAnimationGroupSection & ~0x40) | (bFlag ? 0x40 : 0);')
    source = replace_region(source, '        NiFormArray* loose = DAT_011cb6a0->GetIdleArray(this);',
                            '        if (loose)\n',
                            '        NiFormArray* loose = FnvStartup::GetIdleForms(this, true, true);\n')
    source = source.replace('DAT_011cb6a0->TESIdleManager_AddRootIdleArray(this)',
                            'FnvStartup::GetIdleForms(this, false, true)')
    source = replace_region(source, '    bool conditionsMet = false;', '// @fnv 0x005fe400',
                            '''    return Conditions.ContainsTrait(actionRef, targetRef) &&
           (!recurseUp || !pParentIdle || pParentIdle->IsValidForReferences(actionRef, targetRef, true));
}

''')
    source = replace_region(source, '    if (g_dataHandler->FUN_004516b0()', '// @fnv 0x005ff2e0',
                            '''    if (g_dataHandler && g_dataHandler->FUN_004516b0() && !g_dataHandler->TESDataHandler_GetClearingData() &&
        FnvStartup::IdlesInitialized() && static_cast<const TESForm&>(*this).GetInitialized())
        UnregisterIdleForm();
    Conditions.InitializeConditionItems();
}

''')
    source = replace_region(source, '    if (!IsDeleted() && reinterpret_cast<PerkEntryConditionSet*>',
                            '        bool delayed;', '''    if (!IsDeleted() && Conditions.ContainsTrait(actionRef, targetRef))
    {
''')
    return '#include "fnv_native_animation.h"\n' + source
