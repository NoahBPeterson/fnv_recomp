"""One native collision listener and event ABI for the two Windows targets."""

from x64_startup_tasks import replace_region


def port_contacts(source, path):
    if path == 'include/hkpContactListener.h':
        # The first three virtuals precede the destructor. The stock empty
        # handlers at 004534f0 pop one argument on Win32, including slot 4.
        source = source.replace('class hkpContactListener\n{', 'struct GPContact;\nclass hkpContactListener\n{')
        for method in ('contact0', 'contact1', 'contact2', 'vf05', 'vf06'):
            source = source.replace(f'virtual void {method}();', f'virtual void {method}(void*) {{}}')
        return source.replace('virtual ~hkpContactListener();', 'virtual ~hkpContactListener() = default;').replace(
            'virtual void vf04();', 'virtual void vf04(GPContact*) {}')
    if path == 'include/bhkContactListener.h':
        return source.replace('virtual ~bhkContactListener();', '~bhkContactListener() override = default;')
    if path == 'include/hkpShape.h':
        return source.replace('hkUlong m_userData;', 'std::uintptr_t m_userData;').replace(
            '#include <cstddef>', '#include <cstddef>\n#include <cstdint>')
    if path == 'include/TESObjectREFR.h':
        return source.replace('virtual void vfn_164(int);', 'virtual void SetActorCause(class ActorCause*);').replace(
            'virtual void vfn_168(int);', 'virtual ActorCause* GetActorCause();')
    if path == 'src/havok/physics/utilities/weapons/hkpprojectilegun.cpp':
        source = replace_region(source, '__forceinline void hkpContactListener::contact0() {}',
                                'extern "C" hkMemoryRouter&')
        # 00e45090 is a secondary-base adjustor. C++ adjusts this for us.
        source = source.replace('virtual void contact0();', 'void contact0(void* event) override { vf10(event); }')
        source = source.replace('virtual void vf10();', 'virtual void vf10(void*);')
        source = source.replace('    void UpdateState_00e450b0(int);', '')
        source = replace_region(source, 'struct V\n{\n    virtual void __fastcall f0(int);', '// @fnv 0x00e450b0')
        return source.replace('hkpGunProjectile::UpdateState_00e450b0(int)', 'hkpGunProjectile::vf10(void*)')
    if path == 'src/havok/unplaced/focollisionlistener.cpp':
        return '#include "fnv_native_contact_listener.inl"\n'
    if path == 'include/ExtraActorCause.h':
        return source.replace('SetActorCause(int apCause)', 'SetActorCause(ActorCause* apCause)')
    if path == 'src/fallout_shared/extradatalist.cpp':
        source = source.replace('ExtraActorCause::SetActorCause(int apCause)',
                                'ExtraActorCause::SetActorCause(ActorCause* apCause)')
        source = source.replace('spActorCause.operator=(reinterpret_cast<ActorCause*>(apCause));',
                                'spActorCause = apCause;')
        return replace_region(source, 'struct FUN_0042e930_shell : public BaseExtraList',
                              'extern unsigned int _data_011c16bc;')
    if path == 'src/fallout_shared/actorcause.cpp':
        source = replace_region(source, '// @fnv 0x0066e910', 'struct Holder0042f780', '''
#include "Actor.h"
#include "BGSSaveLoadGame.h"
#include "fnv_native_allocator.h"
#include "fnv_contact_cause.inl"

extern BGSSaveLoadGame* g_BGSSaveLoadGame;
bool FnvContact::SaveLoading() { return g_BGSSaveLoadGame && g_BGSSaveLoadGame->GetSaveGameLoading(); }
void FnvContact::FreeWitness(DetectionViewData* data) { FnvMemory::Free(data); }
void FnvContact::CaptureOrigin(Actor* actor, NiPoint3& pos, Witnesses*& witnesses)
{
    pos = actor->data.Location;
    // 0066e0a0: the process callback receives the actor, unlike the
    // no-argument method currently declared on the partial BaseProcess.
    if (auto* process = actor->pCurrentProcess) {
        using Snapshot = Witnesses* (__thiscall*)(BaseProcess*, Actor*);
        auto** table = *reinterpret_cast<void***>(process);
        witnesses = reinterpret_cast<Snapshot>(table[0xf4 / 4])(process, actor);
    }
}

''')
        source = source.replace('ActorCause_DecRefCount(m_pObject);', 'm_pObject->DecRefCount();')
        return replace_region(source, 'struct VirtObjPlaceholder;', 'class B66E810Node')
    if path == 'src/staging/blk_00660000_od.cpp':
        source = replace_region(source, 'extern G2 g_011d6124;', 'struct SaveItemCls')
        return replace_region(source, 'namespace fnv_0066df40 {', 'extern int DAT_01068a64;')
    if path == 'src/fallout/ai/combat/projectile.cpp':
        return source.replace('ActorCause_GetActorCauseByID(unsigned int);', 'ActorCause_GetActorCauseByID(int);')
    if path == 'src/fallout_shared/extradatalist_rtti_variant.cpp':
        return source.replace('void* __cdecl ActorCause_GetActorCauseByID(int aiActorCauseID);',
                              'class ActorCause;\nActorCause* __cdecl ActorCause_GetActorCauseByID(int aiActorCauseID);')
    if path == 'src/fallout_shared/tesobjectrefr.cpp':
        source = replace_region(source, 'namespace fnv_00567f40 {', '}  // namespace fnv_00567f40')
        source = source.replace('}  // namespace fnv_00567f40', '')
        return replace_region(source, 'TESObjectREFR* __fastcall QUserData(void* this_ptr);',
                              'namespace fnv_00570f70 {', '''
// 0056f930: walk native parents. A movable-static reference is a
// fallback when no enclosing fade node owns a more specific reference.
TESObjectREFR* TESObjectREFR_FindReferenceFor3D(NiAVObject* node)
{
    auto* firstPerson = pPlayer ? pPlayer->GetNode(true) : nullptr;
    TESObjectREFR* fallback = nullptr;
    for (; node; node = node->m_pkParent) {
        if (node == firstPerson)
            return pPlayer;
        auto* fade = node->IsFadeNode();
        if (fade && fade->pUserData) {
            auto* ref = static_cast<TESObjectREFR*>(fade->pUserData);
            auto* base = ref->data.m_pPlacedObject;
            if (!base || base->cFormType != 0x29)
                return ref;
            fallback = ref;
        }
    }
    return fallback;
}

''')
    if path == 'src/bscore/bssimplelist_h_unit.cpp':
        return replace_region(source, 'namespace fnv_00623430 {', 'struct FUN_0066deb0;')
    if path == 'src/staging/blk_00440000_od.cpp':
        source = replace_region(source, 'struct S_00453720_Obj\n{', 'extern float DAT_011dea30;')
        source = replace_region(source, 'struct FUN_00541570_shell\n{', "// Subtracts pt's x, y and z")
        return replace_region(source, 'struct FakeCell\n{', 'struct C4442C0Object;')
    if path == 'include/TESObjectLAND.h':
        return source.replace('NiPoint3* TESObjectLAND_GetMainTexture();',
                              'unsigned int GetContactMaterial(const NiPoint3&);')
    if path in ('src/fallout_shared/tes.cpp', 'src/fallout_shared/tes_ob1_variant.cpp'):
        source = replace_region(source, 'struct Zt5Listener\n{', 'void __cdecl BSWindModifier_SetWind')
        return '#include "fnv_contact_listener.h"\n' + source
    if path in ('src/fallout_shared/tesobjectcell.cpp', 'src/staging/blk_00540000_o2_od_noo2_variant.cpp'):
        decl = 'void* __cdecl FOCollisionListener_GetSingleton();'
        if path.endswith('/tesobjectcell.cpp'):
            source = replace_region(source, 'namespace fnv_00553440 {', 'namespace fnv_00553480 {')
        for name in ('root', 'system'):
            source = source.replace(f'{name}->bhkWorld_AddContactListener(FOCollisionListener_GetSingleton());',
                f'RegisterCollisionListener(reinterpret_cast<bhkWorld*>({name}), FOCollisionListener_GetSingleton());')
        return '#include "fnv_contact_listener.h"\n' + source.replace('extern ' + decl, '').replace(decl, '')
    if path == 'src/havok/physics/dynamics/world/hkpworld.cpp':
        return replace_region(source, 'namespace fnv_00c93a20 {', 'struct FUN_00c93ae0_Vt {')
    if path == 'include/hkpSimpleContactConstraintData.h':
        return source.replace('struct PhysicsMaterial;', 'class PhysicsMaterial;')
    if path == 'src/havok/physics/dynamics/constraint/contact/hkpsimplecontactconstraintdata.cpp':
        return source.replace('struct PhysicsMaterial\n{', 'class PhysicsMaterial\n{\npublic:')
    if path == 'src/fallout/audio/impactmixer.cpp':
        return '#include "fnv_contact_sound.h"\n' + replace_region(
            source, 'struct ImpactData\n{\n    ImpactPoint kPos;', 'struct ImpactSoundForm\n')
    if path == 'src/generated/setting_float_initializers.cpp':
        return replace_region(source, '// @fnv 0x00f63ae0', '// @fnv 0x00f63d20')
    if path == 'src/fallout_shared/havok/teshavokutilities.cpp':
        for n, address in enumerate(('011cfb38', '011ce714', '011cfa88', '011cf92c', '011ce978',
                                     '011ce984', '011ce75c', '011cfd64', '011ce154', '011ce7a4'), 721):
            name = f'originalRuntimeFloatSetting{n}'
            source = source.replace('extern SettingT<GameSettingCollection> ' + name + ';',
                                    f'extern Setting g_{address};').replace(name + '.', f'g_{address}.')
        return source.replace('float threshold = DAT_01013974;', 'float threshold = 1000.f;')
    if path == 'src/staging/blk_00620000_od.cpp':
        return replace_region(source, 'struct FUN_00559450_h\n{',
                              'class GameSettingCollection;\nusing ::SettingT;', 'extern TES* g_TES;\n')
    if path == 'src/staging/blk_00c80000_o2.cpp':
        return replace_region(source, 'struct DispatchObject;\ntypedef int(__thiscall* DispatchAction)',
                              '// FUN_00c80090:', '')
    if path == 'src/fallout/ai/combat/grenadeprojectile.cpp':
        source = replace_region(source, 'struct GPContact\n{', 'struct GPRefVt')
        for side in ('A', 'B'):
            name = 'arEvent->pBody' + side
            source = source.replace(name + '->GetLastNode()', 'FnvContact::Root(' + name + ')').replace(
                '(int)((BSSimpleList<TESFile*>*)' + name + ')->GetNext()', 'static_cast<int>(' + name + '->m_shapeKey)')
        source = source.replace('int iShapeKey = 0;', 'const hkpCdBody* iShapeKey = nullptr;').replace(
            '(int)FnvContact::Root(', 'FnvContact::Root(').replace(
            'NiPoint3*, NiPoint3*, int, int, int))\n        (*(void***)this)[203]',
            'NiPoint3*, NiPoint3*, const hkpCdBody*, int, int))\n        (*(void***)this)[203]')
        source = source.replace('*(const hkVector4*)arEvent->pPoint->_ref_006815c0()', 'arEvent->pPoint->m_position')
        source = source.replace('*(const hkVector4*)((TESForm*)arEvent->pPoint)->GetSourceFiles()',
                                'arEvent->pPoint->m_separatingNormal')
        return '#include "fnv_contact_event.h"\n#include "hkContactPoint.h"\n' + source
    if path == 'include/hkpSimpleConstraintContactMgr.h':
        source = source.replace('struct hkRigidBodyStub;', 'class hkpEntity;').replace(
            'struct hkCdBodyStub;', '').replace('struct hkContactPt;', '')
        source = source.replace('hkRigidBodyStub*', 'hkpEntity*').replace(
            'hkCdBodyStub', 'hkpCdBody').replace('hkContactPt&', 'hkContactPoint&')
        return source.replace('virtual void vf1C();', '''virtual int addToiImpl(const hkpCdBody&, const hkpCdBody&,
        const hkProcessCollisionInputStub&, hkProcessCollisionOutputStub&, float, hkContactPoint&,
        const hkGskCacheStub*, float&, hkCPProperties*);''').replace(
            'virtual void vf20();', 'virtual void removeToiImpl(hkpConstraintOwner*, hkCPProperties*);')
    if path == 'src/havok/physics/dynamics/collide/hkpsimpleconstraintcontactmgr.cpp':
        source = replace_region(source, '// Exe 0x00cfcf80', '#include "../../../../../include/hkBool.h"',
                                '#include <intrin.h>\n#include <algorithm>\nusing LocalM128 = __m128;\n')
        source = replace_region(source, 'struct hkContactPt\n{', 'struct hkProcessCollisionInputStub\n{')
        source = replace_region(source, 'struct hkRigidBodyStub\n{', '// @fnv 0x00cfcf80',
                                '#include "fnv_native_contact_dispatch.inl"\n\n')
        source = replace_region(source, 'struct hkUFloat8q {', 'namespace fnv_00cfd950 {')
        source = replace_region(source, 'struct Obj { unsigned unk000;', 'struct CfdInfoItem {')
        source = source.replace('hkCdBodyStub', 'hkpCdBody').replace('hkContactPt', 'hkContactPoint')
        source = source.replace('id = m_kSimpleContactConstraintData.allocateContactPoint(*owner, &dcp, &cpi);',
                                '''PhysicsMaterial* allocated;
        id = static_cast<hkContactPointId>(m_kSimpleContactConstraintData.allocateContactPoint(*owner, &dcp, &allocated));
        cpi = reinterpret_cast<hkCPProperties*>(allocated);''')
        source = replace_region(source, '    hkRigidBodyStub* rbA = setContactPointProperties',
                                '        removeContactPointImpl(id, output.m_pConstraintOwner);', '''    auto* rbA = setContactPointProperties(a, b, 10000, cpi);
    auto* rbB = FnvContact::Other(m_pHavokConstraint, rbA);
    const float projectedVel = FnvContact::ProjectedSpeed(rbA, rbB, cp);
    cpi->m_fAccumulatedImpulse = 0.f;
    cpi->m_uiUserData = 0;
    GPContact event(&a, &b, &cp, contactCache, cpi, projectedVel, this, &input, &output, 0.f);
    event.SetManifold(id, unk08 == 0, m_usNextProcessCallbackDelay);
    FnvContact::Notify(m_pOwningWorld, rbA, rbB, event);
    if (event.iFlag == 1)
    {
''')
        source = source.replace('event.m_usNextProcessCallbackDelay', 'event.manifold.delay').replace(
            '->m_kContactListeners.getSize()', '->m_contactListeners.m_iElementCount').replace(
            '->ProcessAndReturnValue_00cac860()', '->m_motion.m_inertiaAndMassInv.m_vComponents.m128_f32[3]').replace(
            'cp.getDistance()', 'cp.m_separatingNormal.m_vComponents.m128_f32[3]')
        source = source.replace('void __fastcall ProcessSimpleContactPair(hkpSimpleConstraintContactMgr* mgr, void*, void* firstInput, void* secondInput) {',
                                '''void hkpSimpleConstraintContactMgr::removeToiImpl(hkpConstraintOwner* firstInput, hkCPProperties* secondInput) {
    auto* mgr = this;''')
        for i, name in enumerate(('first', 'second')):
            source = source.replace(name + '[0x102]', f'mgr->m_pHavokConstraint.m_entities[{i}]->m_contactListeners.m_iElementCount')
        return source
    if path == 'src/havok/physics/collide/dispatch/hkpcollisiondispatcher.cpp':
        # Native registration, statistics and destruction share the typed
        # dispatcher. Quality setup lives in fnv_collision_quality.h.
        return '#include "fnv_native_collision_dispatch.inl"\n'
    if path.endswith('/collide/dispatch/agent3bridge/hkpagent3bridge.cpp'):
        return '#include "fnv_native_agent_bridge.inl"\n'
    if path == 'src/havok/physics/dynamics/world/util/hkpworldcallbackutil.cpp':
        return replace_region(source, 'struct S00d01850_Out\n{', '#include <windows.h>')
    if path == 'src/havok/physics/dynamics/entity/util/hkpentitycallbackutil.cpp':
        return replace_region(source, 'struct ListenerEvent\n{', 'struct CEvent;')
    return source
