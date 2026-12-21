// Use the actual manager, native allocator and scene graph. Only the game
// clock, task scheduling and combat-group work are external to this test.
#include "fnv_combat_manager.inl"
#include "fnv_cover_writes.inl"
#include <thread>
#include <cstdio>
#include <cstdlib>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "combat:%d %s\n", __LINE__, #expr); std::abort(); } } while (false)

namespace {
float clockNow;
unsigned advanced, updates, destroyed, stopped, sceneDetaches;
}

namespace FnvCombat {
void AdvanceTimer(float delta) { clockNow += delta; ++advanced; }
float CurrentTime() { return clockNow; }
void DestroyGroup(ActorCombatGroup* group, bool reset)
{
    CHECK(group);
    ++destroyed;
    if (reset)
        ++stopped;
}
void UpdateGroup(ActorCombatGroup* group) { CHECK(group); ++updates; }
void DetachOnSceneThread(NiAVObject* object)
{
    if (object) {
        ++sceneDetaches;
        Detach(object);
    }
}
}

// Same initial values as 00906f60 and 00435de0 in lowprocess and extradataobjects.
TimeoutTimer::TimeoutTimer() : fStartTime(0), fTargetTime(0) {}
CombatTargetTimestamp::CombatTargetTimestamp(float value) : fTimeStamp(value) {}

static void CheckCombatLocks(CombatManager& manager)
{
    auto* cover = manager.GetCoverMap();
    CHECK(cover == manager.pCoverMap);
    auto& lock = cover->Lock;
    CHECK(!lock.m_uiLockState && !lock.m_uiWriterThreadId);
    CHECK(!cover->IsCurrentThreadWriting());
    constexpr unsigned writer = 0x80000000u;
    cover->LockForWrite();
    cover->LockForWrite();
    CHECK(cover->IsCurrentThreadWriting());
    CHECK(lock.TryLockForWrite() && lock.TryLockForWriteAndReserve());
    lock.LockForRead();
    CHECK(lock.TryLockForRead());
    CHECK(lock.m_uiLockState == writer + 6);
    lock.UnlockRead();
    lock.UnlockRead();
    std::thread other([&] {
        CHECK(!cover->IsCurrentThreadWriting());
        CHECK(!lock.TryLockForRead() && !lock.TryLockForWrite());
        CHECK(!lock.TryLockForWriteAndReserve());
        ReleaseOwnedCoverWrites();
    });
    other.join();
    CHECK(cover->IsCurrentThreadWriting() && lock.m_uiLockState == writer + 4);
    ReleaseOwnedCoverWrites();
    CHECK(!lock.m_uiLockState && !lock.m_uiWriterThreadId);
    ReleaseOwnedCoverWrites();

    // A reservation with a reader present reports failure but prevents
    // more readers from entering until a writer retries and releases it.
    lock.LockForRead();
    CHECK(!lock.TryLockForWrite() && lock.m_uiLockState == 1);
    CHECK(!lock.TryLockForWriteAndReserve() && lock.m_uiLockState == writer + 1);
    CHECK(!lock.m_uiWriterThreadId && !lock.TryLockForRead());
    lock.UnlockRead();
    CHECK(lock.m_uiLockState == writer && lock.TryLockForWriteAndReserve());
    CHECK(lock.IsWritingThread());
    lock.UnlockWrite();

    // A blocking writer must wait until both readers release. Join before
    // the next acquisition; do not depend on scheduler timing.
    lock.LockForRead();
    CHECK(lock.TryLockForRead());
    std::thread waiting([&] {
        lock.LockForWrite();
        CHECK(lock.IsWritingThread() && lock.m_uiLockState == writer + 1);
        lock.UnlockWrite();
    });
    while (!(_InterlockedCompareExchange(
        reinterpret_cast<volatile long*>(&lock.m_uiLockState), 0, 0) & writer))
        std::this_thread::yield();
    CHECK(!lock.TryLockForRead() && !lock.m_uiWriterThreadId);
    lock.UnlockRead();
    CHECK(lock.m_uiLockState == writer + 1 && !lock.m_uiWriterThreadId);
    lock.UnlockRead();
    waiting.join();
    CHECK(!lock.m_uiLockState && !lock.m_uiWriterThreadId);
}

#ifdef FNV_TEST_COMBAT_TARGETS
void CheckCombatTargets(CombatManager&);
#endif

void CheckCombatStorage()
{
    CHECK(!g_011f1958);
    g_011f1958 = new CombatManager;
    auto& m = *g_011f1958;
    CheckCombatLocks(m);
#ifdef FNV_TEST_COMBAT_TARGETS
    CheckCombatTargets(m);
#endif
    CHECK(m.iNextGroupID == 1 && m.fCombatMusicStartedTimeStamp.fTimeStamp == -FLT_MAX);
    CHECK(m.pThreatMap->IsEmpty() && m.pTargetMap->IsEmpty() && m.pCoverMap->IsEmpty());
    CHECK(m.CombatGroups.GetSize() == 0 && m.pLocalActorTargetingMap->IsEmpty());
    NiPointer<NiNode> parent(new NiNode(0)), manager(new NiNode(0)), threatNode(new NiNode(0));
    NiPointer<NiNode> targetNode(new NiNode(0)), reservation(new NiNode(0)), cover(new NiNode(0));
    for (NiNode* child : {manager.m_pObject, threatNode.m_pObject, targetNode.m_pObject,
                          reservation.m_pObject, cover.m_pObject})
        parent->AttachChildInAvailableSlot(static_cast<NiAVObject*>(child), true);
    m.spDebugGeometry = manager;
    m.pCoverMap->spCoverSearchDebugGeometry = cover.m_pObject;
    auto* first = reinterpret_cast<Actor*>(uintptr_t(0x12345000));
    auto* second = reinterpret_cast<Actor*>(static_cast<uintptr_t>(
        sizeof(void*) == 8 ? 0x112345000ULL : 0x12345004ULL));
    auto* entry = new CombatTargetData;
    entry->geometry = targetNode.m_pObject;
    entry->actors.pBuffer = entry->actors._Allocate(1);
    entry->actors.pBuffer[0] = second;
    entry->actors.pBuffer = entry->actors._Reallocate(entry->actors.pBuffer, 2);
    entry->actors.pBuffer[1] = first;
    entry->actors.SimpleArrayStorage = entry->actors.iSize = 2;
    m.pTargetMap->SetAt(first, entry);
    m.pTargetMap->SetAt(second, new CombatTargetData);
    CHECK(m.pTargetMap->GetCount() == 2);
    CHECK(m.pTargetMap->GetTargetsForActor(first)->pBuffer[0] == second);
    CHECK(m.pTargetMap->GetTargetsForActor(second)->iSize == 0);
    CHECK(!m.pTargetMap->GetTargetsForActor(nullptr));
    auto* reserved = new ReservedCoverLocation;
    reserved->geometry = reservation.m_pObject;
    auto& slots = reserved->reservations;
    slots.pBuffer = slots._Allocate(2);
    slots.SimpleArrayStorage = slots.iSize = 2;
    slots.pBuffer[1] = {reinterpret_cast<CombatController*>(first), reinterpret_cast<CoverLocation*>(second)};
    CHECK(reinterpret_cast<Actor*>(slots.pBuffer[1].location) == second);
    m.pCoverMap->SetAt(32, reserved);
    m.pLocalActorTargetingMap->SetAt(first, 1);
    m.pLocalActorTargetingMap->SetAt(first, 1ull << 42);
    unsigned __int64 mask = 0;
    CHECK(m.pLocalActorTargetingMap->GetCount() == 1);
    CHECK(m.pLocalActorTargetingMap->GetAt(first, mask) && mask == (1ull << 42));
    m.AddLocalActor(first);
    CHECK(m.pLocalActorTargetingMap->GetAt(first, mask) && mask == (1ull << 42));
    m.RemoveLocalActor(first);
    CHECK(m.pLocalActorTargetingMap->IsEmpty());
    FnvCombat::SetTargeting(m, second, 3, false);
    CHECK(m.pLocalActorTargetingMap->IsEmpty());
    FnvCombat::SetTargeting(m, second, 31, true);
    FnvCombat::SetTargeting(m, second, 32, true);
    CHECK(m.pLocalActorTargetingMap->GetAt(second, mask) && mask == 0xffffffff80000001ULL);
    FnvCombat::SetTargeting(m, second, 31, false);
    CHECK(m.pLocalActorTargetingMap->GetAt(second, mask) && mask == 1);
    FnvCombat::SetTargeting(m, second, 32, false);
    CHECK(m.pLocalActorTargetingMap->GetAt(second, mask) && mask == 0);

    auto* retained = new CombatThreat;
    retained->end = 2;
    m.pThreatMap->SetAt(1, retained);
    auto* expired = new CombatThreat;
    expired->end = 1;
    expired->geometry = threatNode.m_pObject;
    m.pThreatMap->SetAt(38, expired);
    auto* early = new CombatThreat;
    early->end = 0.75f;
    m.pThreatMap->SetAt(75, early);
    auto* group = reinterpret_cast<ActorCombatGroup*>(first);
    m.CombatGroups.SetAtGrow(2, group);
    CHECK(m.CombatGroups.GetSize() == 3 && m.CombatGroups.GetEffectiveSize() == 1);
    FnvCombat::Tick(m, true, 2);
    CHECK(!advanced && !updates && m.pThreatMap->GetCount() == 3);
    {
        FnvCombat::ThreatWriteLock nested(m.pThreatMap->Lock);
        FnvCombat::Tick(m, false, 1);
        CHECK(m.pThreatMap->Lock.m_uiLockState == 0x80000001u);
        CHECK(m.pThreatMap->GetCount() == 2 && threatNode->m_pkParent);
    }
    CHECK(!m.pThreatMap->Lock.m_uiLockState && !m.pThreatMap->Lock.m_uiWriterThreadId);
    FnvCombat::Tick(m, false, 0.25f);
    CHECK(!threatNode->m_pkParent && threatNode->NiRefObject::GetRefCount() == 1);
    CHECK(m.pThreatMap->GetCount() == 1 && updates == 2 && advanced == 2);
    CombatThreat* found = nullptr;
    CHECK(m.pThreatMap->GetAt(1, found) && found == retained);
    CHECK(!m.pThreatMap->GetAt(38, found));
    CHECK(!m.pThreatMap->GetAt(75, found));

    m.iNextGroupID = 25;
    m.Revert(nullptr);
    CHECK(stopped == 1 && destroyed == 1 && sceneDetaches == 2);
    CHECK(m.CombatGroups.GetSize() == 0 && m.iNextGroupID == 25);
    CHECK(m.pThreatMap->IsEmpty() && m.pTargetMap->IsEmpty() && m.pCoverMap->IsEmpty());
    CHECK(m.pLocalActorTargetingMap->IsEmpty());
    for (NiNode* child : {manager.m_pObject, targetNode.m_pObject, reservation.m_pObject, cover.m_pObject})
        CHECK(!child->m_pkParent && child->NiRefObject::GetRefCount() == 1);
    m.CombatGroups.Add(group);
    FnvCombat::DestroyManager();
    CHECK(!g_011f1958 && destroyed == 2 && stopped == 1);
    std::puts("combat: pointer keys, 3 colliding threats, pause, expiry, reset, shutdown, 5 detached nodes");
}
