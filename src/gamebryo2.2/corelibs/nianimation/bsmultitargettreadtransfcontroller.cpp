#include "bsmultitargettreadtransfcontroller_decls.h"
#include "../../../../include/NiControllerTypes.h"
#include "../../../../include/NiQuaternion.h"
#include "../../../../include/NiQuatTransform.h"
#include "../../../../include/NiAVObject.h"
#include "../../../../include/BSBlendTreadTransfInterpolator.h"
#include "../../../../include/NiUpdateData.h"
#include <cstring>

// @fnv 0x00a358a0
NiInterpolator* BSMultiTargetTreadTransfController::GetInterpolator(unsigned short index) const
{
    return &entries[index];
}
// Increments DAT_011f36a0 and, when the previous value was zero, calls FUN_00aa2080 with DAT_00a2d8a0 and DAT_00a2de70.
// @fnv 0x00a2e180
GlobalObject_00a2e180::GlobalObject_00a2e180()
{
    if (DAT_011f36a0++ == 0)
        NiStaticDataManager_AddLibrary(&DAT_00a2d8a0, &DAT_00a2de70);
}

// @fnv 0x00a35950
// src: COMMUNITY 0x00a35950
const NiRTTI* BSMultiTargetTreadTransfController::GetRTTI() const
{
    return &NiControllerTypes::MultiTargetTread;
}

// @fnv 0x00a35e90
const char* BSMultiTargetTreadTransfController::GetTargetName(unsigned short index) const
{
    return targets[index]->target->m_kName.m_kHandle;
}

// @fnv 0x00a35fc0
void BSMultiTargetTreadTransfController::SetInterpolatorTarget(unsigned short index, NiAVObject* target)
{
    targets[index]->target = target;
    if (target)
        target->SetSelectiveUpdateTransformsOverride(true);
}

// @fnv 0x00a35910
unsigned short BSMultiTargetTreadTransfController::FindTarget(NiAVObject* target) const
{
    for (unsigned short i = 0; i < targetCount; ++i)
        if (targets[i]->target == target)
            return i;
    return INVALID_INDEX;
}

// @fnv 0x00a35f30
unsigned short BSMultiTargetTreadTransfController::GetTargetIndex(const NiFixedString& id) const
{
    // Unlike the C-string lookup, the PC loop is bounded by the blend count.
    for (unsigned short i = 0; i < blendCount; ++i)
        if (targets[i]->target && GetTargetName(i) == id.m_kHandle)
            return i;
    return INVALID_INDEX;
}

// @fnv 0x00a35eb0
unsigned short BSMultiTargetTreadTransfController::GetTargetIndex(const char* name) const
{
    if (name)
        for (unsigned short i = 0; i < targetCount; ++i)
            if (targets[i]->target && std::strcmp(GetTargetName(i), name) == 0)
                return i;
    return INVALID_INDEX;
}

// @fnv 0x00a35f70
void BSMultiTargetTreadTransfController::SetTargetEntry(
    unsigned short index, NiAVObject* target, unsigned short blendIndex, TargetLink* link)
{
    TargetSlot& slot = *targets[index];
    slot.target = target;
    slot.link = link;
    slot.blendIndex = blendIndex;
    if (target)
        target->SetSelectiveUpdateTransformsOverride(true);
}

// The PC factory and clone initialize the same empty controller.
BSMultiTargetTreadTransfController::BSMultiTargetTreadTransfController()
    : entries(nullptr), blendCount(0), targets(nullptr), targetCount(0)
{}

void _NiFree_00aa10f0(void* memory);

// @fnv 0x00a35960
BSMultiTargetTreadTransfController::~BSMultiTargetTreadTransfController()
{
    delete[] entries;
    for (unsigned short i = 0; i < targetCount; ++i)
        delete targets[i];
    _NiFree_00aa10f0(targets);
}

// @fnv 0x00a35a10
NiObject* BSMultiTargetTreadTransfController::MakeClone(CloningProcess& process)
{
    auto* clone = new BSMultiTargetTreadTransfController();
    NiInterpController::CopyMemberData(clone, process);
    return clone;
}

// @fnv 0x00a358b0
void BSMultiTargetTreadTransfController::SetActiveTimeRange(float start, float end)
{
    for (unsigned short i = 0; i < blendCount; ++i)
        entries[i].SetActiveTimeRange(start, end);
}

// @fnv 0x00a35900
NiBlendInterpolator* BSMultiTargetTreadTransfController::GetBlendInterpolator(
    unsigned short index, bool, bool, float, unsigned char)
{
    return &entries[index];
}

// PC slots 50/54 share 00D070A0 (ret 8), and slot 53 returns null at 00A38DE0.
void BSMultiTargetTreadTransfController::SetInterpolator(NiInterpolator*, unsigned short) {}
void BSMultiTargetTreadTransfController::SetInterpolatorForTarget(NiInterpolator*, unsigned short) {}
NiInterpolator* BSMultiTargetTreadTransfController::GetInterpolatorAtIndex(unsigned short) { return nullptr; }

// @fnv 0x00a2fac0
bool BSMultiTargetTreadTransfController::ControlsTransform(NiInterpolator* interpolator, unsigned short) const
{
    return interpolator->IsTransformValueSupported();
}

// @fnv 0x00a35fe0
unsigned short BSMultiTargetTreadTransfController::AddInterpolatorTarget(
    NiAVObject* target, unsigned short blendIndex, TargetLink* link)
{
    const unsigned short index = FindTarget(nullptr);
    if (index != INVALID_INDEX)
    {
        TargetSlot& slot = *targets[index];
        slot.link = link;
        slot.blendIndex = blendIndex;
        slot.target = target;
        target->SetSelectiveUpdateTransformsOverride(true);
    }
    return index;
}

extern "C" __declspec(dllimport) long __stdcall InterlockedIncrement(long volatile*);
extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(long volatile*);
inline unsigned int NiAtomicIncrement(unsigned int& v)
{
    return InterlockedIncrement((long*)&v);
}
inline unsigned int NiAtomicSubtract(unsigned int& v)
{
    return InterlockedDecrement((long*)&v);
}

class RefObj
{
  public:
    virtual ~RefObj();
    virtual void DeleteThis();
    void IncRefCount()
    {
        NiAtomicIncrement(m_uiRefCount);
    }
    void DecRefCount()
    {
        if (!NiAtomicSubtract(m_uiRefCount))
            DeleteThis();
    }
    unsigned int m_uiRefCount;
};

template <class T> class SmartPtr
{
  public:
    SmartPtr(T* p = 0) throw() : m_pObject(p)
    {
        if (m_pObject != 0)
            m_pObject->IncRefCount();
    }
    ~SmartPtr() throw()
    {
        if (m_pObject != 0)
            m_pObject->DecRefCount();
    }
    SmartPtr& operator=(const SmartPtr& ptr) throw()
    {
        if (m_pObject != ptr.m_pObject)
        {
            if (m_pObject != 0)
                m_pObject->DecRefCount();
            m_pObject = ptr.m_pObject;
            if (m_pObject != 0)
                m_pObject->IncRefCount();
        }
        return *this;
    }
    T* m_pObject;
};

struct Entry
{
    RefObj* m_p;
    int m_04, m_08, m_0c;
    void Clear() throw();
};
struct Entry2
{
    int m_00, m_04, m_08, m_0c, m_10;
    void Clear() throw();
};
struct Holder
{
    int m_00, m_04, m_08, m_0c, m_10;
    Entry* m_14;
    Entry2* m_18;
    void AssignInterpolatorRef(unsigned int idx, SmartPtr<RefObj>& out) throw();
    void NiControllerSequence_RemoveInterpolator_0(unsigned int idx);
};

void Holder::AssignInterpolatorRef(unsigned int idx, SmartPtr<RefObj>& out) throw()
{
    SmartPtr<RefObj> sp = m_14[idx].m_p;
    m_14[idx].Clear();
    m_18[idx].Clear();
    out = sp;
}

// Clears the entry at idx by moving its RefObj into a temporary SmartPtr, which releases it when the pointer goes out of scope.
// @fnv 0x00a32b80
// src: COMMUNITY 0x00a32b80
// pdb: NiControllerSequence::RemoveInterpolator | NiControllerSequence.obj | retail, object-file run extension, low
// pdb note: debug build links it to NiControllerSequence::GetKeyTimeAtDivFreq
// pdb params: uiIndex
// pdb locals: spinterpolator
void Holder::NiControllerSequence_RemoveInterpolator_0(unsigned int uiIndex)
{
    SmartPtr<RefObj> sp;
    AssignInterpolatorRef(uiIndex, sp);
}

// @fnv 0x00a35840
void BSMultiTargetTreadTransfController::LoadBinary(NiStream& stream)
{
    NiInterpController::LoadBinary(stream);
}

// @fnv 0x00a35c00
void BSMultiTargetTreadTransfController::Update(NiUpdateData& update)
{
    if (!(m_uiObjectFlags & 8))
        return;

    NiQuatTransform value;
    for (unsigned short i = 0; i < blendCount; ++i)
    {
        if (!entries[i].UpdateTransform(update.GetTime(), nullptr, value))
            continue;
        const float phase = entries[i].fCurrLerp;
        for (unsigned short j = 0; j < targetCount; ++j)
        {
            const TargetSlot& slot = *targets[j];
            if (slot.blendIndex != i || !slot.target || !(slot.target->m_uFlags & 2))
                continue;

            const auto& a = slot.link->start;
            const auto& b = slot.link->end;
            const float complement = 1.f - phase;
            const NiQuaternion first(a.m_kRotate, a.qy, a.qz, a.qw);
            const NiQuaternion last(b.m_kRotate, b.qy, b.qz, b.qw);
            NiQuaternion rotation(1.f, 0.f, 0.f, 0.f);
            rotation.Slerp(complement, last, first);
            auto& local = slot.target->m_kLocal;
            local.m_Translate.x = a.m_kTranslate * complement + b.m_kTranslate * phase;
            local.m_Translate.y = a.y * complement + b.y * phase;
            local.m_Translate.z = a.z * complement + b.z * phase;
            rotation.ToRotationMatrix(local.m_Rotate);
        }
    }
}
