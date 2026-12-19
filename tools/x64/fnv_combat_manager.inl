// Shared by the native game owner and the two Windows lifetime tests.
#define FNV64_NITARRAY_INLINE_BODIES
#define FNV64_NIPOINTER_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "fnv_combat_storage.h"
#include "fnv_combat_maps.inl"
#include "fnv_combat_api.h"
#include "ActorCombatGroup.h"
#include <memory>
#include <cfloat>
#include <intrin.h>

extern "C" __declspec(dllimport) unsigned long __stdcall GetCurrentThreadId();
extern "C" __declspec(dllimport) void __stdcall Sleep(unsigned long);

namespace FnvCombat {
// Called by the target and reservation destructors. The task producer takes
// a strong reference before these objects release their own smart pointer.
void DetachOnSceneThread(NiAVObject* object);

inline void Detach(NiAVObject* object)
{
    if (object && object->m_pkParent)
        object->m_pkParent->RemoveObject(object);
}

template<class K, class V>
void DeleteValues(NiTMap<K,V*>& map)
{
    void* pos = map.GetFirstPos();
    while (pos) {
        K key{};
        V* value = nullptr;
        map.GetNext(pos, key, value);
        delete value;
    }
    map.RemoveAll();
}

// BSReadWriteLock uses the top bit for write ownership and the low bits
// for recursion. The writer must clear its ID before dropping the last bit.
class ThreatWriteLock {
    CombatThreatMap::ReadWriteLock& lock;
    static constexpr unsigned writer = 0x80000000u;
    volatile long* State() { return reinterpret_cast<volatile long*>(&lock.m_uiLockState); }
public:
    explicit ThreatWriteLock(CombatThreatMap::ReadWriteLock& value) : lock(value)
    {
        const auto id = GetCurrentThreadId();
        for (;;) {
            auto state = static_cast<unsigned>(_InterlockedCompareExchange(
                State(), static_cast<long>(writer | 1), 0));
            if (!state) {
                _InterlockedExchange(reinterpret_cast<volatile long*>(&lock.m_uiWriterThreadId),
                                     static_cast<long>(id));
                return;
            }
            if ((state & writer) && static_cast<unsigned>(_InterlockedCompareExchange(
                    reinterpret_cast<volatile long*>(&lock.m_uiWriterThreadId), 0, 0)) == id) {
                _InterlockedIncrement(State());
                return;
            }
            Sleep(0);
        }
    }
    ThreatWriteLock(const ThreatWriteLock&) = delete;
    ThreatWriteLock& operator=(const ThreatWriteLock&) = delete;
    ~ThreatWriteLock()
    {
        if (lock.m_uiLockState != (writer | 1)) {
            _InterlockedDecrement(State());
            return;
        }
        _InterlockedExchange(reinterpret_cast<volatile long*>(&lock.m_uiWriterThreadId), 0);
        _InterlockedExchange(State(), 0);
    }
};
}

CombatThreat::~CombatThreat() { FnvCombat::Detach(geometry); }
CombatTargetData::~CombatTargetData() { FnvCombat::DetachOnSceneThread(geometry); }
ReservedCoverLocation::~ReservedCoverLocation() { FnvCombat::DetachOnSceneThread(geometry); }

CombatCoverMap::CombatCoverMap() : NiTMap(37), Lock{} {}
CombatTargetMap::CombatTargetMap() : NiTMap(37) {}
CombatThreatMap::CombatThreatMap() : NiTMap(37), Lock{} {}

CombatCoverMap::~CombatCoverMap()
{
    FnvCombat::DeleteValues<unsigned, ReservedCoverLocation>(*this);
    FnvCombat::Detach(spCoverSearchDebugGeometry);
}

CombatTargetMap::~CombatTargetMap()
{
    FnvCombat::DeleteValues<Actor*, CombatTargetData>(*this);
}

CombatThreatMap::~CombatThreatMap()
{
    FnvCombat::DeleteValues<unsigned, CombatThreat>(*this);
}

void CombatThreatMap::UpdateThreats(float now)
{
    FnvCombat::ThreatWriteLock guard(Lock);
    void* pos = GetFirstPos();
    while (pos) {
        unsigned key = 0;
        CombatThreat* threat = nullptr;
        GetNext(pos, key, threat); // save the successor before freeing this node
        if (threat && now > threat->end) {
            delete threat;
            RemoveAt(key);
        }
    }
}

BSSimpleArray<Actor*>* CombatTargetMap::GetTargetsForActor(Actor* actor)
{
    CombatTargetData* data = nullptr;
    return GetAt(actor, data) && data ? &data->actors : nullptr;
}

CombatManager* g_011f1958 = nullptr;

CombatManager::CombatManager()
    : CombatGroups(0, 1), pLocalActorTargetingMap(nullptr), pThreatMap(nullptr),
      pCoverMap(nullptr), pTargetMap(nullptr), fCombatMusicStartedTimeStamp(-FLT_MAX),
      iNextGroupID(1)
{
    ResetFormData();
}

void CombatManager::ResetFormData()
{
    std::unique_ptr<CombatCoverMap> cover(new CombatCoverMap);
    std::unique_ptr<CombatThreatMap> threats(new CombatThreatMap);
    std::unique_ptr<CombatTargetMap> targets(new CombatTargetMap);
    auto* local = new NiTMap<Actor*, unsigned __int64>(37);
    pCoverMap = cover.release();
    pThreatMap = threats.release();
    pTargetMap = targets.release();
    pLocalActorTargetingMap = local;
}

namespace FnvCombat {
void DestroyGroup(ActorCombatGroup* group, bool reset);
void UpdateGroup(ActorCombatGroup* group);
void AdvanceTimer(float delta);
float CurrentTime();

void DestroyManager()
{
    delete g_011f1958;
    g_011f1958 = nullptr;
}
}

CombatManager::~CombatManager() { ClearData(false); }

// 00992a50 and 00992b00 use SHL r32,CL followed by CDQ. Express both
// operations in unsigned arithmetic; shifting a C++ int by 32 is undefined.
// The radius query at 00992c0d independently uses a full-width shift.
namespace FnvCombat {
unsigned __int64 TargetBit(unsigned slot)
{
    const unsigned bit = 1u << (slot & 31u);
    return bit & 0x80000000u ? (0xffffffff00000000ULL | bit) : bit;
}

void SetTargeting(CombatManager& manager, Actor* actor, unsigned slot, bool add)
{
    auto& map = *manager.pLocalActorTargetingMap;
    unsigned __int64 mask = 0;
    if (!map.GetAt(actor, mask) && !add)
        return;
    const auto bit = TargetBit(slot);
    if (add && !(mask & bit))
        map.SetAt(actor, mask | bit);
    else if (!add && (mask & bit))
        map.SetAt(actor, mask & ~bit);
}
}

void CombatManager::AddLocalActor(Actor* actor)
{
    unsigned __int64 mask = 0;
    if (!pLocalActorTargetingMap->GetAt(actor, mask))
        pLocalActorTargetingMap->SetAt(actor, 0);
}

void CombatManager::RemoveLocalActor(Actor* actor)
{
    pLocalActorTargetingMap->RemoveAt(actor);
}

void CombatManager::TargetLocalActor(Actor* actor, ActorCombatGroup* group)
{
    FnvCombat::SetTargeting(*this, actor, group->slot, true);
}

void CombatManager::UntargetLocalActor(Actor* actor, ActorCombatGroup* group)
{
    FnvCombat::SetTargeting(*this, actor, group->slot, false);
}

void CombatManager::AddCombatGroupTarget(ActorCombatGroup* group, Actor* actor)
{
    TargetLocalActor(actor, group);
}

void CombatManager::NotifyCombatGroupRemovedTarget(ActorCombatGroup* group, Actor* actor)
{
    UntargetLocalActor(actor, group);
}

void CombatManager::AddCombatGroupMember(ActorCombatGroup*, Actor* actor)
{
    AddLocalActor(actor);
}


void CombatManager::ClearData(bool reset)
{
    for (unsigned i = 0; i < CombatGroups.GetSize(); ++i)
        if (auto* group = CombatGroups.GetAt(i))
            FnvCombat::DestroyGroup(group, reset);
    CombatGroups.RemoveAll();
    delete pCoverMap;
    pCoverMap = nullptr;
    delete pThreatMap;
    pThreatMap = nullptr;
    delete pTargetMap;
    pTargetMap = nullptr;
    delete pLocalActorTargetingMap;
    pLocalActorTargetingMap = nullptr;
    FnvCombat::Detach(spDebugGeometry);
    spDebugGeometry = static_cast<NiNode*>(nullptr);
}

void CombatManager::Revert(BGSLoadGameBuffer*)
{
    ClearData(true);
    ResetFormData();
}

namespace FnvCombat {
void Tick(CombatManager& manager, bool paused, float delta)
{
    if (paused)
        return;
    AdvanceTimer(delta);
    for (unsigned i = 0; i < manager.CombatGroups.GetSize(); ++i)
        if (auto* group = manager.CombatGroups.GetAt(i))
            UpdateGroup(group);
    manager.pThreatMap->UpdateThreats(CurrentTime());
}
}
