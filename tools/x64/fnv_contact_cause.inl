// PC 0044bbc0 / 0066e2b0 / 0066df40 / 0066e330.
// The registry owns list links, not references. Witness records, on the
// other hand, belong to the cause and are freed on the last release.
#include "ActorCause.h"
#include <intrin.h>
#include <cstddef>

static_assert(offsetof(ActorCause, iRefCount) == sizeof(void*) * 2 + 16);
static_assert(sizeof(ActorCause) == (sizeof(void*) == 4 ? 28 : 40));
namespace FnvContact {
bool SaveLoading();
void FreeWitness(DetectionViewData*);
void CaptureOrigin(Actor*, NiPoint3&, BSSimpleList<DetectionViewData*>*&);

template<class List>
void Unlink(List& head)
{
    auto* next = head.m_pkNext;
    head.m_item = next ? next->m_item : nullptr;
    if (next) {
        head.m_pkNext = next->m_pkNext;
        next->m_pkNext = nullptr;
        delete next;
    }
}

using Causes = BSSimpleList<ActorCause*>;
using Witnesses = BSSimpleList<DetectionViewData*>;
}

template<> inline BSSimpleList<ActorCause*>::BSSimpleList() : m_item(nullptr), m_pkNext(nullptr) {}
template<> inline BSSimpleList<ActorCause*>::~BSSimpleList()
{
    while (m_pkNext)
        FnvContact::Unlink(*this);
}
template<> inline BSSimpleList<DetectionViewData*>::BSSimpleList() : m_item(nullptr), m_pkNext(nullptr) {}
template<> inline BSSimpleList<DetectionViewData*>::~BSSimpleList()
{
    while (m_pkNext)
        FnvContact::Unlink(*this);
}

FnvContact::Causes ActorCause::ms_kActorCauseList;
namespace FnvContact {
void RegisterCause(ActorCause* item)
{
    auto& head = ActorCause::ms_kActorCauseList;
    if (head.m_item) {
        auto* link = new Causes;
        link->m_item = head.m_item;
        link->m_pkNext = head.m_pkNext;
        head.m_pkNext = link;
    }
    head.m_item = item;
}
}

extern int DAT_011d60cc;
ActorCause::ActorCause(Actor* actor)
{
    UpdateState_0066e010(actor);
}

ActorCause* ActorCause::UpdateState_0066e010(Actor* actor)
{
    pActor = actor;
    pWitnesses = nullptr;
    kOrigin.x = kOrigin.y = kOrigin.z = 0.f;
    if (actor)
        FnvContact::CaptureOrigin(actor, kOrigin, pWitnesses);
    iRefCount = 0;
    m_14 = static_cast<unsigned>(DAT_011d60cc++);
    FnvContact::RegisterCause(this);
    return this;
}

void ActorCause::ClearActorCauseList(BGSLoadGameBuffer*)
{
    while (ms_kActorCauseList.m_pkNext)
        FnvContact::Unlink(ms_kActorCauseList);
    ms_kActorCauseList.m_item = nullptr;
}

ActorCause* ActorCause_GetActorCauseByID(int id)
{
    if (id >= 0)
        for (auto* node = &ActorCause::ms_kActorCauseList; node; node = node->m_pkNext)
            if (node->m_item && node->m_item->m_14 == static_cast<unsigned>(id))
                return node->m_item;
    return nullptr;
}

void ActorCause::IncRefCount()
{
    _InterlockedIncrement(reinterpret_cast<volatile long*>(&iRefCount));
}

unsigned int ActorCause::DecRefCount()
{
    const auto remaining = _InterlockedDecrement(reinterpret_cast<volatile long*>(&iRefCount));
    if (!remaining)
        delete this;
    return static_cast<unsigned>(remaining);
}

unsigned short ActorCause::GetCount()
{
    return static_cast<unsigned short>(_InterlockedCompareExchange(
        reinterpret_cast<volatile long*>(&iRefCount), 0, 0));
}
unsigned short ActorCause::GetRefCount_0047d3d0() { return GetCount(); }

ActorCause::~ActorCause()
{
    pActor = nullptr;
    if (pWitnesses) {
        while (pWitnesses->m_item) {
            FnvContact::FreeWitness(pWitnesses->m_item);
            FnvContact::Unlink(*pWitnesses);
        }
        delete pWitnesses;
        pWitnesses = nullptr;
    }
    // 0066e810 unlinks discarded load entries itself, after destruction.
    if (m_iFadeIndex == -1 && FnvContact::SaveLoading())
        return;
    auto& head = ms_kActorCauseList;
    if (head.m_item == this) {
        FnvContact::Unlink(head);
        return;
    }
    for (auto* prev = &head; prev->m_pkNext; prev = prev->m_pkNext) {
        auto* link = prev->m_pkNext;
        if (link->m_item == this) {
            prev->m_pkNext = link->m_pkNext;
            link->m_pkNext = nullptr;
            delete link;
            return;
        }
    }
}
