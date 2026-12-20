// gamebryo2.2/corelibs/niparticle/nipsysemitterctlr.cpp: particle emitter controllers (39 functions)

#include "NiObject.h"
#include "NiRefObject_inline.h"
#include "../../../../include/NiBoolInterpController.h"
#include "../../../../include/NiBoolInterpolator.h"
#include "../../../../include/NiInterpController.h"
#include "../../../../include/NiInterpolator.h"
#include "../../../../include/NiBlendInterpolator.h"
#include "../../../../include/NiBlendFloatInterpolator.h"
#include "../../../../include/NiBlendBoolInterpolator.h"
#include "../../../../include/NiParticleSystem.h"
#include "../../../../include/NiPSysEmitter.h"
#include "../../../../include/NiUpdateData.h"
#include "NiTrackRecords.h"
#include "../nianimation/niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"
#include "../../../../include/NiPSysEmitterCtlr.h"
#include "../../../../include/NiPointer.h"
#include "../../../../include/NiPSysModifierBoolCtlr.h"
#include "../../../../include/NiPSysModifierCtlr.h"
#include "../../../../include/NiSingleInterpController.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiTPrimitiveSet_float_.h"
#include "../../../../include/NiTSet_float_NiTMallocInterface_float___.h"
#include "../../../../include/NiTimeController.h"
#include "../../../../include/NiFloatInterpolator.h"
#include "nipsysemitterctlr_external.h"
#include "NiBoolDataPointer.inl"
#include "NiBoolTrack.h"
#include "NiTrackCallbacks.h"
#include "../../../../include/BSFadeNode.h"
#include "../../../../include/MemoryManager.h"
#include "../../../../include/StrArr.h"
#include <new>

template <class T> inline NiPointer<T>::NiPointer() : m_pObject(0)
{}

template <class T> inline NiPointer<T>::~NiPointer()
{
    if (m_pObject != 0)
        m_pObject->DecRefCount();
}

template <class T> inline NiPointer<T>::operator T*() const
{
    return m_pObject;
}

template <class T> inline T* NiPointer<T>::operator->() const
{
    return m_pObject;
}

inline void NiInterpolator::IncRefCount()
{
    NiRefObject::IncRefCount();
}

inline void NiInterpolator::DecRefCount()
{
    NiRefObject::DecRefCount();
}

// @fnv 0x00c1bdf0
// pdb: NiPSysEmitterCtlr::LoadBinary | NiPSysEmitterCtlr.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiPSysEmitterCtlr::LoadBinary(NiStream& kStream)
{
    NiPSysModifierCtlr::LoadBinary(kStream);
    kStream.ResetStreamState();
}

// Calls the base ProcessClone, then clones the interpolator stored in the member if it is non-null.
// @fnv 0x00c1bdc0
// pdb: NiPSysEmitterCtlr::ProcessClone | NiPSysEmitterCtlr.obj | retail, upstream name already matches, high
// pdb params: kCloning
void NiPSysEmitterCtlr::ProcessClone(CloningProcess& kCloning)
{
    NiPSysModifierCtlr::ProcessClone(kCloning);
    NiInterpolator* interpolator = m_spEmitterActiveInterpolator.m_pObject;
    if (interpolator)
        interpolator->ProcessClone(kCloning);
}

// @fnv 0x00c1bd30
// pdb: NiPSysEmitterCtlr::CopyMembers | NiPSysEmitterCtlr.obj | debug, call graph, medium
// pdb params: pkDest, kCloning
void NiPSysEmitterCtlr::CopyMemberData(NiPSysEmitterCtlr* destination, CloningProcess& arProcess)
{
    NiPSysModifierCtlr::CopyMemberData(destination, arProcess);

    NiInterpolator* source = m_spEmitterActiveInterpolator.m_pObject;
    if (source)
    {
        NiInterpolator* cloned = static_cast<NiInterpolator*>(source->MakeClone(arProcess));

        NiInterpolator* oldInterpolator = destination->m_spEmitterActiveInterpolator.m_pObject;
        if (oldInterpolator != cloned)
        {
            if (oldInterpolator)
                oldInterpolator->DecRefCount();
            destination->m_spEmitterActiveInterpolator.m_pObject = cloned;
            if (cloned)
                cloned->IncRefCount();
        }
    }

    if ((destination->m_uiObjectFlags & 0x6) == 0 && destination->m_fPhase == 0.0f)
        destination->m_fPhase = GetRandomNumber() / DAT_01029790 * DAT_01017a40;
}

// @fnv 0x00c1c0e0
// pdb: NiPSysEmitterCtlr::LinkObject | NiPSysEmitterCtlr.obj | retail, upstream name already matches, high
// pdb params: kStream
// pdb locals: spData, uiNumKeys, pkFloatInterp, eEmitterActiveKeyType, pkBirthRateKeys, pkBoolInterp, eBirthRateKeyType, ucSize, pkEmitterActiveKeys
void NiPSysEmitterCtlr::LinkObject(NiStream& kStream)
{
    NiPSysModifierCtlr::LinkObject(kStream);

    if (kStream.m_uiNifFileVersion < 0x0a010068)
    {
        NiObject* data = kStream.GetLoadedObject();
        if (!data)
            return;

        data->IncRefCount();

        auto* floatInterpolator = new NiFloatInterpolator(nullptr);
        unsigned int* fields = reinterpret_cast<unsigned int*>(data);
        floatInterpolator->SetAnimationKeys(reinterpret_cast<TimedAnimationKey*>(fields[3]), fields[2],
                                           static_cast<NiAnimationKey::KeyType>(fields[4]));
        fields[2] = 0;
        fields[3] = 0;
        fields[4] = 0;
        reinterpret_cast<unsigned char*>(data)[0x14] = 0;
        SetInterpolator(floatInterpolator, 0);

        NiBoolInterpolator* boolMemory = static_cast<NiBoolInterpolator*>(NiPSysEmitterCtlr::operator new(0x18));
        NiBoolInterpolator* boolInterpolator;
        if (boolMemory)
            boolInterpolator = ::new (boolMemory) NiBoolInterpolator(nullptr);
        else
            boolInterpolator = 0;

        boolInterpolator->SetAnimationKeys(reinterpret_cast<void*>(fields[7]), fields[8], fields[6]);
        fields[6] = 0;
        fields[7] = 0;
        reinterpret_cast<unsigned char*>(data)[0x24] = 0;
        SetInterpolator(boolInterpolator, 1);
        data->DecRefCount();
        return;
    }

    if ((m_uiObjectFlags & 0x6) == 0 && m_fPhase == 0.0f)
        m_fPhase = GetRandomNumber() / DAT_01029790 * DAT_01017a40;

    NiInterpolator* active = static_cast<NiInterpolator*>(kStream.GetLoadedObject());
    NiInterpolator* old = m_spEmitterActiveInterpolator.m_pObject;
    if (old != active)
    {
        if (old)
            old->DecRefCount();
        m_spEmitterActiveInterpolator.m_pObject = active;
        if (active)
            active->IncRefCount();
    }
}

// Constructor entry points not yet declared by the shared controller headers.
void __fastcall ConstructInterpController(NiInterpController* controller) throw();
extern void* kVtbl_NiSingleInterpController;

// @fnv 0x00a38e00
// pdb: NiSingleInterpController::NiSingleInterpController | NiSingleInterpController.obj | retail, call graph, medium
NiSingleInterpController* __fastcall ConstructSingleInterpController(NiSingleInterpController* controller)
{
    ConstructInterpController(controller);
    *(void**)controller = &kVtbl_NiSingleInterpController;
    controller->m_spInterpolator.m_pObject = 0;
    return controller;
}

struct GlobalObjectO2_00a7b610;
// @fnv 0x00a537e0
const NiRTTI* NiBoolData::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00c1ba30
// src: XBOX_PDB 0x00c1ba30
// pdb: NiPSysEmitterCtlr::Stop | NiPSysEmitterCtlr.obj | debug, upstream name already matches, high
void __fastcall NiPSysEmitterCtlr_Stop(NiPSysEmitterCtlr* self, int unused)
{
    self->m_fLastScaledTime = DAT_01015f5c;
    self->NiTimeController::Stop();
}

extern const char* const g_01203340_arg1;
// @fnv 0x00c1c2f0
// src: COMMUNITY 0x00c1c2f0
const char* const* __cdecl NiPSysEmitterCtlr_GetRTTI()
{
    return &g_01203340_arg1;
}

extern int DAT_011ae754;
extern int DAT_011ae758;

// @fnv 0x00c1ba50
// src: XBOX_PDB 0x00c1ba50
// pdb: NiPSysEmitterCtlr::GetInterpolatorID | NiPSysEmitterCtlr.obj | debug, upstream name already matches, high
// pdb params: usIndex
const char* const* __stdcall NiPSysEmitterCtlr_GetInterpolatorID(unsigned short usIndex)
{
    if (usIndex == 0)
        return reinterpret_cast<const char* const*>(DAT_011ae754);
    int r = (usIndex != 1) - 1;
    r = r & DAT_011ae758;
    return reinterpret_cast<const char* const*>(r);
}

// Stores pkInterpolator into the interpolator slot at offset 0x34 (ref-counted) when usIndex is 0, or at offset 0x40 when usIndex is 1.
// @fnv 0x00c1bcc0
// pdb: NiPSysEmitterCtlr::SetInterpolator | NiPSysEmitterCtlr.obj | debug, upstream name already matches, high
// pdb params: pkInterpolator, usIndex
void NiPSysEmitterCtlr::SetInterpolator(NiInterpolator* pkInterpolator, unsigned short usIndex)
{
    if (usIndex == 0)
    {
        char* p = (char*)this + 0x34;
        NiPointer<NiInterpolator>* pInterpolatorPtr = (NiPointer<NiInterpolator>*)p;
        if (pInterpolatorPtr->m_pObject != pkInterpolator)
        {
            if (pInterpolatorPtr->m_pObject)
                pInterpolatorPtr->m_pObject->DecRefCount();
            pInterpolatorPtr->m_pObject = pkInterpolator;
            if (pInterpolatorPtr->m_pObject)
                pInterpolatorPtr->m_pObject->IncRefCount();
        }
    }
    else if (usIndex == 1)
    {
        char* p = (char*)this + 0x40;
        NiPointer<NiInterpolator>* pInterpolatorPtr = (NiPointer<NiInterpolator>*)p;
        *pInterpolatorPtr = pkInterpolator;
    }
}

// @fnv 0x00a53a10
// Unlike ReplaceAnim the deleting destructor frees the counted array directly.
NiBoolData::~NiBoolData()
{
    NiStepPosKey_DeleteArray(m_pkKeys);
}

extern "C" int __cdecl NiStricmp(const char*, const char*);
extern const unsigned short DAT_NiInterpController_INVALID_INDEX;
// Compares pcID against two strings and returns 0, 1, or DAT_NiInterpController_INVALID_INDEX when neither matches.
// @fnv 0x00c1ba80
// pdb: NiPSysEmitterCtlr::GetInterpolatorIndex | NiPSysEmitterCtlr.obj | retail, vtable slot, high
// pdb params: pcID
unsigned short __stdcall GetInterpControllerIndex(const char* pcID)
{
    if (NiStricmp(pcID, (const char*)DAT_011ae754) == 0)
        return 0;
    if (NiStricmp(pcID, (const char*)DAT_011ae758) == 0)
        return 1;
    return DAT_NiInterpController_INVALID_INDEX;
}

// @fnv 0x00c1bad0
NiInterpolator* NiPSysEmitterCtlr::GetInterpolatorAtIndex(unsigned short index)
{
    if (index == 0)
        return new NiFloatInterpolator(0.f);
    if (index == 1)
        return new NiBoolInterpolator(false);
    return nullptr;
}

// @fnv 0x00495d50
NiInterpolator* NiBlendInterpolator::GetInterpolator(unsigned char index) const
{
    if (m_ucInterpCount == 1 && index == m_ucSingleIdx)
        return m_pkSingleInterpolator;
    return m_pkInterpArray[index].m_spControllerInterpolator.m_pObject;
}

// @fnv 0x00c1bb90
float NiBlendInterpolator::GetLastEvaluationTime(unsigned char index) const
{
    if (m_ucInterpCount == 1 && index == m_ucSingleIdx)
        return m_fSingleTime;
    return m_pkInterpArray[index].m_fLastEvaluationTime;
}

// Returns the NiInterpolator pointer stored at offset 0x34 for index 0, at 0x40 for index 1, otherwise null.
// @fnv 0x00c1bc90
// pdb: NiPSysEmitterCtlr::GetInterpolator | NiPSysEmitterCtlr.obj | debug, vtable slot, medium
// pdb params: usIndex
NiInterpolator* NiPSysEmitterCtlr::GetInterpolator(unsigned short index) const
{
    if (index == 0)
        return m_spInterpolator.m_pObject;
    if (index == 1)
        return m_spEmitterActiveInterpolator.m_pObject;
    return nullptr;
}

bool __stdcall FUN_00a57780(NiStream& kStream);
// Calls FUN_00a57780, then if the interpolator at offset 0x40 is non-null, registers its streamables with kStream; returns true.
// @fnv 0x00c1be10
// pdb: NiPSysEmitterCtlr::RegisterStreamables | NiPSysEmitterCtlr.obj | retail, object-file gap fill, high
// pdb params: kStream
bool __fastcall RegisterEmitterInterpolatorStreamables(NiPSysEmitterCtlr* self, int unused, NiStream& kStream)
{
    if (!FUN_00a57780(kStream))
        return false;
    NiInterpolator* pkEmitter = self->m_spEmitterActiveInterpolator.m_pObject;
    if (pkEmitter)
        pkEmitter->RegisterStreamables(kStream);
    return true;
}

// The shared modifier controller does not yet declare its SaveBinary override.
void SaveModifierCtlrBinary();

// @fnv 0x00c1be40
// pdb: NiPSysEmitterCtlr::SaveBinary | NiPSysEmitterCtlr.obj | retail, object-file gap fill, high
// pdb params: kStream
void __fastcall SaveEmitterBinary(NiPSysEmitterCtlr* self, int unused, NiStream& kStream)
{
    reinterpret_cast<void(__thiscall*)(NiPSysModifierCtlr*, NiStream&)>(&SaveModifierCtlrBinary)(self, kStream);
    kStream.SaveLinkID(self->m_spEmitterActiveInterpolator.m_pObject);
}

void* __cdecl _NiMalloc(unsigned int);
void __cdecl _NiFree(void*);

// The stored counts are capacity at +4 and used elements at +8, despite the legacy field names.
// @fnv 0x00c1beb0
void NiTPrimitiveSet_float_::Reallocate(unsigned int uiNewCapacity)
{
    if (uiNewCapacity == m_uiElementCount)
        return;
    float* pfNewData;
    if (uiNewCapacity > 0)
    {
        pfNewData = static_cast<float*>(_NiMalloc(uiNewCapacity * sizeof(float)));
        for (unsigned int i = 0; i < m_uiAllocatedCapacity; ++i)
            pfNewData[i] = m_pBase[i];
    }
    else
    {
        pfNewData = 0;
    }
    _NiFree(m_pBase);
    m_pBase = pfNewData;
    m_uiElementCount = uiNewCapacity;
}

bool __fastcall CheckSingleInterpTarget(NiSingleInterpController* controller);
struct B00c1bff0
{
    void* FUN_00c1b0f0(void*);
};
struct M00c1bff0
{
    virtual void v0();
    virtual void v1();
    virtual void* v2();
};
extern int g_01202500_arg1;
struct EmitterTargetCheck : NiPSysEmitterCtlr
{
    bool NiPSysEmitterCtlr_TargetIsRequiredType();
};
// Checks FUN_00a38df0, resolves a modifier via reinterpret_cast<B00c1bff0*>(m_pkTarget)->FUN_00c1b0f0(&m_kTargetModifierName), then scans its RTTI chain for g_01202500_arg1 and returns whether it is found.
// @fnv 0x00c1bff0
// src: XBOX_PDB 0x00c1bff0
// pdb: NiPSysEmitterCtlr::TargetIsRequiredType | NiPSysEmitterCtlr.obj | retail, upstream name already matches, high
// pdb locals: pkModifier
bool EmitterTargetCheck::NiPSysEmitterCtlr_TargetIsRequiredType()
{
    if (!CheckSingleInterpTarget(this))
        return false;
    M00c1bff0* pkModifier = (M00c1bff0*)reinterpret_cast<B00c1bff0*>(m_pkTarget)->FUN_00c1b0f0(&m_kModifierName);
    if (!pkModifier)
        return false;
    void* pRttiEntry = pkModifier->v2();
    for (; pRttiEntry; pRttiEntry = *(void**)((char*)pRttiEntry + 4))
    {
        if (pRttiEntry == (void*)&g_01202500_arg1)
            return true;
    }
    return false;
}

// Grows the storage when full, then appends the value.
// @fnv 0x00c1c240
void NiTPrimitiveSet_float_::PushBack(float const& afValue)
{
    if (m_uiAllocatedCapacity == m_uiElementCount)
    {
        unsigned int n = m_uiElementCount > 0 ? m_uiElementCount + m_uiElementCount : 1;
        Reallocate(n);
    }
    m_pBase[m_uiAllocatedCapacity++] = afValue;
}

void __fastcall DestroyModifierCtlr(NiPSysModifierCtlr* controller);
struct EmitterRelease : NiPSysEmitterCtlr
{
    void Release();
};
// Frees the pointer at offset 0x50, decrements the ref count of the interpolator at offset 0x40, then calls FUN_00c312a0.
// @fnv 0x00c1c300
void EmitterRelease::Release()
{
    _NiFree(m_kParticleAges.m_pBase);
    NiInterpolator* p = m_spEmitterActiveInterpolator.m_pObject;
    if (p)
        p->DecRefCount();
    DestroyModifierCtlr(this);
}

void __cdecl _delete(void*, unsigned int);
struct EmitterDestroy : NiPSysEmitterCtlr
{
    void* ReleaseAndMaybeDelete(unsigned int);
};
// Frees the pointer at offset 0x50, decrements the ref count of the object at 0x40, calls FUN_00c312a0, and deletes this if flag bit 0 is set.
// @fnv 0x00c1c340
void* EmitterDestroy::ReleaseAndMaybeDelete(unsigned int flag)
{
    _NiFree(m_kParticleAges.m_pBase);
    NiObject* pk = m_spEmitterActiveInterpolator.m_pObject;
    if (pk)
        pk->DecRefCount();
    DestroyModifierCtlr(this);
    if (flag & 1)
        _delete(this, 0x5c);
    return this;
}

namespace fnv_00c2b7d0 {
struct RTTI_00c2b7d0
{
    int _0;
    RTTI_00c2b7d0* m_pkBase;
};
extern RTTI_00c2b7d0 g_01202500_arg1;
struct S_00c31530
{
    bool IsTargetParticleSystem(void* pkTarget);
};
struct S_00c1b0f0
{
    void* FUN_00c1b0f0(void* p);
};
struct Mod_00c2b7d0
{
    virtual void _v0();
    virtual void _v1();
    virtual RTTI_00c2b7d0* _v2();
};
struct Holder00c2b7d0
{
    bool NiPSysEmitterCtlr_InterpTargetIsCorrectType(void* pkTarget);
};
// Checks the target via IsTargetParticleSystem, resolves a modifier from this+0x38, then walks its RTTI base chain looking for g_01202500_arg1.
// @fnv 0x00c2b7d0
// src: XBOX_PDB 0x00c2b7d0
// pdb: NiPSysEmitterCtlr::InterpTargetIsCorrectType | NiPSysEmitterCtlr.obj | retail, upstream name already matches, high
// pdb params: pkTarget
// pdb locals: pkModifier
bool Holder00c2b7d0::NiPSysEmitterCtlr_InterpTargetIsCorrectType(void* pkTarget)
{
    void* pkModifier;
    if (!((S_00c31530*)this)->IsTargetParticleSystem(pkTarget))
        return false;
    pkModifier = ((S_00c1b0f0*)pkTarget)->FUN_00c1b0f0((void*)((char*)this + 0x38));
    if (!pkModifier)
        return false;
    RTTI_00c2b7d0* pkRTTI = ((Mod_00c2b7d0*)pkModifier)->_v2();
    if (!pkRTTI)
        return false;
    for (; pkRTTI; pkRTTI = pkRTTI->m_pkBase)
    {
        if (pkRTTI == &g_01202500_arg1)
            return true;
    }
    return false;
}
}  // namespace fnv_00c2b7d0

// @fnv 0x00c1bbc0
// pdb: NiPSysEmitterCtlr::GuaranteeTimeRange | NiPSysEmitterCtlr.obj | retail, vtable slot, high
// pdb params: fStartTime, fEndTime
void __fastcall SetEmitterActiveTimeRange(NiPSysEmitterCtlr* self, int unused, float afValue1, float afValue2)
{
    self->NiSingleInterpController::SetActiveTimeRange(afValue1, afValue2);
    NiInterpolator* pk = self->m_spEmitterActiveInterpolator.m_pObject;
    if (pk)
        pk->SetActiveTimeRange(afValue1, afValue2);
}

struct FUN_00a40520
{
    FUN_00a40520(bool, float, unsigned char);
};
struct FUN_00a40520_shell
{
    NiBlendInterpolator* FUN_00a40520(bool, float, unsigned char);
};
struct FUN_00a56560_shell
{
    NiBlendInterpolator* ConstructBlendInterpolator(bool, float, unsigned char);
};
// Allocates a 0x34-byte NiBlendInterpolator and constructs variant 0 or 1 based on usIndex, returning null otherwise.
// @fnv 0x00c1bb20
// src: XBOX_PDB 0x00c1bb20
// pdb: NiPSysEmitterCtlr::CreateBlendInterpolator | NiPSysEmitterCtlr.obj | retail, upstream name already matches, high
// pdb params: usIndex, bManagerControlled, bAccumulateAnimations, fWeightThreshold, ucArraySize
NiBlendInterpolator* __stdcall NiPSysEmitterCtlr_CreateBlendInterpolator(unsigned short usIndex, bool bAccumulateAnimations,
                                            bool bManagerControlled, float fWeightThreshold, unsigned char ucArraySize)
{
    if (usIndex == 0)
    {
        void* p = BSFadeNode::operator new(0x34);
        if (p)
            return reinterpret_cast<FUN_00a40520_shell*>(p)->FUN_00a40520(bAccumulateAnimations, fWeightThreshold,
                                                                          ucArraySize);
    }
    else if (usIndex == 1)
    {
        void* p = BSFadeNode::operator new(0x34);
        if (p)
            return reinterpret_cast<FUN_00a56560_shell*>(p)->ConstructBlendInterpolator(bAccumulateAnimations,
                                                                                        fWeightThreshold, ucArraySize);
    }
    return 0;
}

char* __cdecl _FUN_00a7d330(char*);
void __stdcall AppendModifierInfo(StrArr*);

// @fnv 0x00c1ce70
// pdb: NiPSysEmitterCtlr::GetViewerStrings | NiPSysEmitterCtlr.obj | retail, call graph, high
// pdb params: pkStrings
void __fastcall AppendEmitterViewerStrings(NiPSysEmitterCtlr* self, int unused, StrArr* pkStrings)
{
    AppendModifierInfo(pkStrings);
    char* pcString = _FUN_00a7d330((char*)g_01203340_arg1);
    unsigned int uiIndex = pkStrings->m_usSize;
    unsigned int uiSize = pkStrings->m_usMaxSize;
    if (uiIndex >= uiSize)
    {
        unsigned int uiGrow = pkStrings->m_usGrowBy;
        pkStrings->SetSize(uiGrow + uiIndex);
    }
    pkStrings->SetAt(uiIndex, pcString);
    NiInterpolator* pkInterp = self->m_spEmitterActiveInterpolator.m_pObject;
    if (pkInterp)
    {
        void** vtbl = *(void***)pkInterp;
        void(__thiscall * fn)(NiInterpolator*, StrArr*) = (void(__thiscall*)(NiInterpolator*, StrArr*))vtbl[0x60 / 4];
        fn(pkInterp, pkStrings);
    }
}

extern int DAT_0109a864;

struct S_00a56be0
{
    void* unk00;
    int unk04;
    volatile int unk08;
    volatile int unk0c;
    volatile int unk10;

    void FUN_00a5d3a0();
    S_00a56be0* Initialize();
};

// @fnv 0x00a56be0
// pdb: NiAlphaController::~NiAlphaController | NiAlphaController.obj | debug, object-file run extension, low
S_00a56be0* S_00a56be0::Initialize()
{
    this->FUN_00a5d3a0();

    unk08 = 0;
    unk00 = &DAT_0109a864;
    unk0c = 0;
    unk10 = 0;

    return this;
}

// @fnv 0x00c1bf10
// Legacy emitters transfer the array, preserving a previously allocated data object.
void NiBoolInterpolator::SetAnimationKeys(void* keys, unsigned keyType, unsigned count)
{
    if (count) {
        if (!m_spBoolData.m_pObject)
            m_spBoolData = new NiBoolData;
        m_spBoolData->ReplaceAnim(static_cast<BooleanKey*>(keys), count,
                                  static_cast<NiAnimationKey::KeyType>(keyType));
        m_uiLastIdx = 0;
    } else if (m_spBoolData.m_pObject) {
        m_spBoolData->ReplaceAnim(nullptr, 0, NiAnimationKey::NOINTERP);
    }
}

// @fnv 0x00c1bf90
NiBoolInterpolator* NiPSysEmitterCtlr::GetActiveInterpolator()
{
    // Update checks both inputs before dispatch. A direct bool can supply a specialized view.
    if (auto* active = m_spEmitterActiveInterpolator->IsNiBoolInterpolator())
        return active;

    NiInterpolator* source = m_spEmitterActiveInterpolator.m_pObject;
    auto* blend = source ? static_cast<NiBlendBoolInterpolator*>(
        source->DynamicCast(&NiBlendBoolInterpolator::ms_RTTI)) : nullptr;
    if (!blend)
        return nullptr;
    const unsigned char index = blend->FindHighestWeightIndex();
    return index == 0xff ? nullptr : static_cast<NiBoolInterpolator*>(blend->GetInterpolator(index));
}

extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(long volatile*);

extern char* g_pcC1C280NullString;

char* __cdecl FUN_00a5b690(const char* pcString);

static const float NI_INFINITY = 3.402823466e+38f;
static const float INVALID_FLOAT = -NI_INFINITY;

class BC1C280FixedString
{
  public:
    BC1C280FixedString(const char* pcString) throw()
    {
        if (pcString == 0)
            m_kHandle = g_pcC1C280NullString;
        else
            m_kHandle = FUN_00a5b690(pcString);
    }
    ~BC1C280FixedString() throw()
    {
        if (m_kHandle != g_pcC1C280NullString)
            InterlockedDecrement((long*)(m_kHandle - 8));
    }

    char* m_kHandle;
};

// The shared modifier header lacks the named-constructor declaration.
class BC1C280Base : public NiPSysModifierCtlr
{
public:
    BC1C280Base(const BC1C280FixedString& name) throw();
    virtual ~BC1C280Base();
};

struct BC1C280Tracker
{
    BC1C280Tracker() : m_pkTarget(0), m_uiCount(0), m_fLastValue(INVALID_FLOAT), m_bModifierActive(false)
    {}

    void* m_pkTarget;
    unsigned int m_uiCount;
    float m_fLastValue;
    bool m_bModifierActive;
};

struct BC1C280Links
{
    BC1C280Links() : m_pkFirst(0), m_pkSecond(0), m_pkThird(0)
    {}

    void* m_pkFirst;
    void* m_pkSecond;
    void* m_pkThird;
};

class FUN_00c1c280_cls : public BC1C280Base
{
  public:
    FUN_00c1c280_cls(const char* pcName) throw();
    virtual ~FUN_00c1c280_cls();

    BC1C280Tracker m_kTracker;
    BC1C280Links m_kLinks;
};

// Constructs the object by forwarding pcName to the BC1C280Base base-class constructor.
// @fnv 0x00c1c280
FUN_00c1c280_cls::FUN_00c1c280_cls(const char* pcName) throw() : BC1C280Base(pcName)
{}

// The shared emitter has no declaration for this operation; it needs no additional storage.
struct EmitterKeyTimeRange : NiPSysEmitterCtlr
{
    void UpdateKeyTimeRange();
};

// @fnv 0x00c1bc10
// pdb: NiPSysEmitterCtlr::ResetTimeExtrema | NiPSysEmitterCtlr.obj | retail, vtable slot, high
// pdb locals: fLoKeyTime, fHiKeyTime
void EmitterKeyTimeRange::UpdateKeyTimeRange()
{
    if ((bool)(static_cast<unsigned short>((m_uiObjectFlags & MANAGERCONTROLLED_MASK) >> 5) & 1))
        return;
    m_spInterpolator->GetInterpolatorTimeRange(m_fLoKeyTime, m_fHiKeyTime);
    float fBegin;
    float fSecondEnd;
    m_spEmitterActiveInterpolator->GetInterpolatorTimeRange(fBegin, fSecondEnd);
    if (fBegin < m_fLoKeyTime)
        m_fLoKeyTime = fBegin;
    if (fSecondEnd > m_fHiKeyTime)
        m_fHiKeyTime = fSecondEnd;
}

namespace fnv_00c1be60 {
class NiBaseC1B : public NiPSysEmitterCtlr
{
public:
    bool BaseIsEqual(NiObject* object);
    bool NiPSysEmitterCtlr_IsEqual(NiObject* object);
};

// @fnv 0x00c1be60
// src: XBOX_PDB 0x00c1be60
// pdb: NiPSysEmitterCtlr::IsEqual | NiPSysEmitterCtlr.obj | retail, upstream name already matches, high
// pdb params: pkObject
// pdb locals: pkDest
bool NiBaseC1B::NiPSysEmitterCtlr_IsEqual(NiObject* pkObject)
{
    if (!BaseIsEqual(pkObject))
        return false;

    NiBaseC1B* pkOther = (NiBaseC1B*)pkObject;
    if ((!pkOther->m_spEmitterActiveInterpolator && m_spEmitterActiveInterpolator) || (pkOther->m_spEmitterActiveInterpolator && !m_spEmitterActiveInterpolator))
        return false;
    if (pkOther->m_spEmitterActiveInterpolator && !pkOther->m_spEmitterActiveInterpolator->IsEqual(m_spEmitterActiveInterpolator))
        return false;
    return true;
}
}  // namespace fnv_00c1be60

// PC 011ae75c is the ordinary emitter limit, not the multi-target emitter limit.
unsigned short DAT_011ae75c = 15;
// @fnv 0x00c1c3c0
// src: XBOX_RETAIL_PDB 0x00c1c3c0
// pdb: NiPSysEmitterCtlr::EmitParticles | NiPSysEmitterCtlr.obj | retail, call graph, high
// pdb params: fTime, fCurTime, fLastTime, fEmitStart, fEmitStop, fBirthRate
// pdb locals: usLastNumParticles, fParticleAge, usNewParticles, fCurDelta, fLastDelta, usCurNumParticles, us
void NiPSysEmitterCtlr::EmitParticles(float fTime, float fCurTime, float fLastTime, float fEmitStart, float fEmitStop,
                                     float fBirthRate)
{
    if (fBirthRate > 0.0f && fEmitStart < fEmitStop && fEmitStart < fCurTime && fLastTime < fEmitStop)
    {
        float fDuration = ((fCurTime <= fEmitStop) ? fCurTime - fEmitStart : fEmitStop - fEmitStart);
        float fStart = 0.0f;
        if (fEmitStart <= fLastTime)
            fStart = fLastTime - fEmitStart;
        // The two products truncate separately, then subtraction wraps at sixteen bits.
        unsigned short first = static_cast<unsigned short>(static_cast<int>(static_cast<double>(fStart) * fBirthRate));
        const auto end = static_cast<unsigned short>(static_cast<int>(static_cast<double>(fDuration) * fBirthRate));
        unsigned short count = static_cast<unsigned short>(end - first);
        if (count > DAT_011ae75c)
            count = DAT_011ae75c;
        const float inverseRate = 1.0f / fBirthRate;
        m_kParticleAges.m_uiAllocatedCapacity = 0;
        for (unsigned int i = 0; i < count; ++i)
        {
            ++first;
            const float age = static_cast<float>(fDuration - first * static_cast<double>(inverseRate));
            m_kParticleAges.PushBack(age);
        }
        static_cast<NiPSysEmitter*>(m_pkModifier)->vf41(fTime, count, m_kParticleAges.m_pBase);
    }
}

// @fnv 0x00a368f0
unsigned char NiBlendInterpolator::FindHighestWeightIndex() const
{
    if (m_ucInterpCount == 1)
        return m_ucSingleIdx;
    float bestWeight = 0.0f;
    unsigned char best = 0xff;
    for (unsigned i = 0; i < m_ucArraySize; ++i)
    {
        const float weight = m_pkInterpArray[i].m_fNormalizedWeight;
        if (weight > bestWeight)
        {
            bestWeight = weight;
            best = static_cast<unsigned char>(i);
        }
    }
    return best;
}

// @fnv 0x00c1c040
// NiInterpController slot 57: check channel compatibility, including derived interpolators.
bool NiPSysEmitterCtlr::ControlsTransform(NiInterpolator* source, unsigned short index) const
{
    if (!source)
        return false;
    if (index == 0)
        return source->IsKindOfType(&NiFloatInterpolator::ms_RTTI) ||
               source->IsKindOfType(&NiBlendFloatInterpolator::ms_RTTI);
    if (index == 1)
        return source->IsKindOfType(&NiBoolInterpolator::ms_RTTI) ||
               source->IsKindOfType(&NiBlendBoolInterpolator::ms_RTTI);
    return false;
}

struct ParticleAgeSet : NiTPrimitiveSet_float_
{
    ParticleAgeSet()
    {
        m_pBase = 0;
        m_uiElementCount = 0;
        m_uiAllocatedCapacity = 0;
    }
};

// The shared modifier header lacks its constructor declaration.
void __fastcall ConstructModifierCtlr(NiPSysModifierCtlr* controller) throw();
static const float kNegInfinity = -3.402823466e+38f;

// @fnv 0x00c1c390
inline NiPSysEmitterCtlr* __fastcall ConstructEmitterCtlr(NiPSysEmitterCtlr* controller) throw()
{
    ConstructModifierCtlr(controller);
    *(void**)controller = &kVtbl_NiPSysEmitterCtlr;
    controller->m_spEmitterActiveInterpolator.NiPointer<NiInterpolator>::NiPointer();
    controller->m_fLastScaledTime = kNegInfinity;
    controller->m_bLastActive = false;
    reinterpret_cast<ParticleAgeSet*>(&controller->m_kParticleAges)->ParticleAgeSet::ParticleAgeSet();
    return controller;
}

// @fnv 0x00c1c570
// pdb: NiPSysEmitterCtlr::CreateClone | NiPSysEmitterCtlr.obj | retail, object-file gap fill, high
// pdb params: kCloning
// pdb locals: pkObject
NiObject* NiPSysEmitterCtlr::MakeClone(CloningProcess& kCloning)
{
    NiPSysEmitterCtlr* clone = static_cast<NiPSysEmitterCtlr*>(NiPSysEmitterCtlr::operator new(sizeof(NiPSysEmitterCtlr)));
    clone = clone ? ConstructEmitterCtlr(clone) : 0;
    CopyMemberData(clone, kCloning);
    return clone;
}

// @fnv 0x00c1c5e0
// src: XBOX_RETAIL_PDB 0x00c1c5e0
// pdb: NiPSysEmitterCtlr::CreateObject | NiPSysEmitterCtlr.obj | retail, object-file gap fill, high
// pdb locals: pkObject
NiPSysEmitterCtlr* __cdecl NiPSysEmitterCtlr_CreateObject()
{
    NiPSysEmitterCtlr* controller = static_cast<NiPSysEmitterCtlr*>(NiPSysEmitterCtlr::operator new(sizeof(NiPSysEmitterCtlr)));
    if (controller)
        return ConstructEmitterCtlr(controller);
    return 0;
}

// Updates the particle controller time and emits particles over the active intervals between the old and new times using the rate interpolator.
// @fnv 0x00c1c630
// src: XBOX_PDB 0x00c1c630
// pdb: NiPSysEmitterCtlr::Update | NiPSysEmitterCtlr.obj | retail, upstream name already matches, high
// pdb params: UpdateData
// pdb locals: bDone, pemitter, pkFloatInterp, eEmitterActiveKeyType, bFloatScaledTime, uiLastEmitterActiveIdx, fBoolScaledTime, pkBoolInterp, uiNumEmitterActiveKeys, bLastActive, ucEmitterActiveSize, bCurActive, iLoopCounter, fFloatScaledTime, fScaledTime, bBoolScaledTime, pkEmitterActiveKeys, fLastScaledTime, pkBlendBool, ucIndex, pkBlendFloat, fLoopDeltaTime, fBeginKeyTime, pkBirthRateKeys ...
void NiPSysEmitterCtlr::Update(NiUpdateData& update)
{
    if (m_fLastTime > update.fTime)
        m_fLastScaledTime = kNegInfinity;
    if (!m_pkTarget || !m_pkModifier)
        return;
    if (m_uiObjectFlags & 0x20)
        m_fScaledTime = kNegInfinity;
    if (m_fLastTime != kNegInfinity && !(m_uiObjectFlags & 6) &&
        update.fTime - m_fLastTime > static_cast<NiPSysEmitter*>(m_pkModifier)->m_fLifeSpan)
        m_fLastTime = update.fTime;
    if (DontDoUpdate(update.fTime))
        return;
    if (!m_spEmitterActiveInterpolator.m_pObject || !m_spInterpolator.m_pObject)
        return;
    float activeBlendTime = kNegInfinity;
    if (m_spEmitterActiveInterpolator->IsKindOfType(&NiBlendBoolInterpolator::ms_RTTI))
    {
        auto* blend = static_cast<NiBlendInterpolator*>(m_spEmitterActiveInterpolator.m_pObject);
        blend->NormalizeWeights();
        unsigned char index = blend->FindHighestWeightIndex();
        if (index != 0xff)
            activeBlendTime = blend->GetLastEvaluationTime(index);
    }
    NiBoolInterpolator* emitterActive = GetActiveInterpolator();
    bool activeTimeSet = activeBlendTime != kNegInfinity;
    float birthRateTime = kNegInfinity;
    if (m_spInterpolator->IsKindOfType(&NiBlendFloatInterpolator::ms_RTTI))
    {
        auto* blend = static_cast<NiBlendInterpolator*>(m_spInterpolator.m_pObject);
        blend->NormalizeWeights();
        unsigned char index = blend->FindHighestWeightIndex();
        if (index != 0xff)
            birthRateTime = blend->GetLastEvaluationTime(index);
    }
    NiFloatInterpolator* rateInterp = GetBirthRateInterpolator();
    bool rateTimeSet = birthRateTime != kNegInfinity;
    if (!emitterActive || !rateInterp)
        return;
    float newTime = m_fScaledTime;
    // The PC uses the birth-rate time even when only the active blend has a valid time.
    if (activeTimeSet || rateTimeSet)
        newTime = birthRateTime;
    if ((m_uiObjectFlags & 0x20) && m_pkLastBirthRateInterpolator != rateInterp)
    {
        m_fLastScaledTime = newTime;
        emitterActive->UpdateBool(newTime, m_pkTarget, m_bLastActive);
        m_pkLastBirthRateInterpolator = rateInterp;
        return;
    }
    m_pkLastBirthRateInterpolator = rateInterp;
    const unsigned int activeCount = emitterActive->NiBoolInterpolator::GetColorKeyCount(0);
    const auto activeType = emitterActive->NiBoolInterpolator::GetKeyType(0);
    const unsigned char boolKeySize = emitterActive->NiBoolInterpolator::GetColorKeySize(0);
    NiAnimationKey* emitterKeys = emitterActive->NiBoolInterpolator::GetChannelKeys(0);
    if (!activeCount && !emitterActive->GetChannelPosed(0))
        return;
    if (emitterActive->GetChannelPosed(0))
    {
        bool activeInterp;
        emitterActive->UpdateBool(0.0f, m_pkTarget, activeInterp);
        if (activeInterp == 0)
            return;
        float oldTime = m_fLastScaledTime;
        float offset = static_cast<NiParticleSystem*>(m_pkTarget)->m_fLastTime;
        m_fLastScaledTime = newTime;
        float rateValue;
        if (rateInterp->GetChannelPosed(0))
        {
            float deltaTime;
            deltaTime = newTime - oldTime;
            if (newTime < oldTime)
            {
                oldTime = 0.0f;
                deltaTime = newTime;
            }
            if (!rateInterp->UpdateFloat(0.0f, m_pkTarget, rateValue))
                return;
            EmitParticles(deltaTime + offset, newTime, oldTime, 0.0f, newTime, rateValue);
            return;
        }
        const unsigned int rateCount = rateInterp->NiFloatInterpolator::GetColorKeyCount(0);
        const unsigned char ucRateSize = rateInterp->NiFloatInterpolator::GetColorKeySize(0);
        NiAnimationKey* birthKeys = rateInterp->NiFloatInterpolator::GetChannelKeys(0);
        float rateBegin = birthKeys->GetTime();
        float rateEnd = birthKeys->GetKeyPointerByIndex(rateCount - 1, ucRateSize)->GetTime();
        float deltaTime = 0.0f;
        if (oldTime > newTime)
        {
            const double dDelta = static_cast<double>(rateEnd) - oldTime;
            rateInterp->UpdateFloat((float)(dDelta * 0.5 + oldTime), m_pkTarget, rateValue);
            deltaTime = (float)dDelta;
            EmitParticles(offset + deltaTime, rateEnd, oldTime, rateBegin, rateEnd, rateValue);
            oldTime = birthKeys->GetTime();
        }
        const double dDelta = static_cast<double>(newTime) - oldTime;
        rateInterp->UpdateFloat((float)(dDelta * 0.5 + oldTime), m_pkTarget, rateValue);
        EmitParticles((float)(offset + dDelta + deltaTime), newTime, oldTime, rateBegin, newTime, rateValue);
        return;
    }
    const auto activeKey = [emitterKeys, boolKeySize](unsigned int index) {
        return reinterpret_cast<const TrackBoolKey*>(emitterKeys->GetKeyPointerByIndex(index, boolKeySize));
    };
    unsigned int uiLastIndex = 0;
    bool bActive = NiTrackSampling::SampleBool(newTime, emitterKeys, activeType, activeCount,
                                                &uiLastIndex, boolKeySize) != 0;
    if (m_fLastScaledTime == kNegInfinity)
    {
        m_bLastActive = bActive;
        m_fLastScaledTime = newTime;
        return;
    }
    float oldTime = m_fLastScaledTime;
    bool bLastActive = m_bLastActive;
    m_bLastActive = bActive;
    m_fLastScaledTime = newTime;
    bool stopLoop = false;
    long iLoop = 0;
    while (!stopLoop && iLoop < 20)
    {
        bool isWrapped = false;
        if (oldTime > newTime)
            isWrapped = true;
        unsigned long beginIndex;
        if (bLastActive)
        {
            for (beginIndex = activeCount; beginIndex > 0; --beginIndex)
            {
                const TrackBoolKey* pkActiveKey = activeKey(beginIndex - 1);
                if (pkActiveKey->time <= oldTime && !pkActiveKey->value)
                    break;
            }
        }
        else
        {
            for (beginIndex = 0; beginIndex < activeCount; ++beginIndex)
            {
                const TrackBoolKey* pkActiveKey;
                pkActiveKey = activeKey(beginIndex);
                if (pkActiveKey->time > oldTime && (isWrapped || pkActiveKey->time <= newTime) && pkActiveKey->value)
                    break;
            }
            if (beginIndex == activeCount)
            {
                if (!isWrapped)
                    break;
                for (beginIndex = 0; beginIndex < activeCount; ++beginIndex)
                {
                    const TrackBoolKey* pkActiveKey = activeKey(beginIndex);
                    if (newTime > pkActiveKey->time && pkActiveKey->value)
                        break;
                }
                if (beginIndex == activeCount)
                    break;
            }
        }
        unsigned long uiEnd;
        for (uiEnd = beginIndex; uiEnd < activeCount; ++uiEnd)
        {
            if (!activeKey(uiEnd)->value)
                break;
        }
        if (uiEnd == activeCount)
            --uiEnd;
        const TrackBoolKey* pkBegin = activeKey(beginIndex);
        const TrackBoolKey* pkEnd = activeKey(uiEnd);
        float fCurrentEnd, intervalStart, birthBegin, birthEnd;
        float rateValue;
        if (isWrapped)
        {
            if (oldTime < pkEnd->time)
            {
                fCurrentEnd = activeKey(activeCount - 1)->time;
                intervalStart = oldTime;
                birthBegin = pkBegin->time;
                birthEnd = pkEnd->time;
                float fSampleTime = static_cast<float>(birthBegin + 0.5 * (static_cast<double>(birthEnd) - birthBegin));
                rateInterp->UpdateFloat(fSampleTime, m_pkTarget, rateValue);
            }
            else
            {
                fCurrentEnd = newTime;
                intervalStart = emitterKeys->GetTime();
                birthBegin = pkBegin->time;
                if (pkEnd->time < newTime)
                    birthEnd = pkEnd->time;
                else
                    birthEnd = newTime;
                float fSampleTime;
                fSampleTime = static_cast<float>(birthBegin + 0.5 * (static_cast<double>(birthEnd) - birthBegin));
                rateInterp->UpdateFloat(fSampleTime, m_pkTarget, rateValue);
            }
        }
        else if (pkEnd->time < newTime)
        {
            fCurrentEnd = pkEnd->time;
            intervalStart = oldTime;
            birthBegin = pkBegin->time;
            birthEnd = pkEnd->time;
            float fSampleTime = static_cast<float>(birthBegin + 0.5 * (static_cast<double>(birthEnd) - birthBegin));
            rateInterp->UpdateFloat(fSampleTime, m_pkTarget, rateValue);
        }
        else
        {
            fCurrentEnd = newTime;
            intervalStart = oldTime;
            birthBegin = pkBegin->time;
            birthEnd = pkEnd->time;
            rateInterp->UpdateFloat(newTime, m_pkTarget, rateValue);
        }
        float offset = static_cast<NiParticleSystem*>(m_pkTarget)->m_fLastTime;
        if (isWrapped)
            offset = (m_fHiKeyTime - m_fLoKeyTime) + offset;
        EmitParticles(offset + newTime - oldTime, fCurrentEnd, intervalStart, birthBegin, birthEnd,
                                rateValue);
        if (pkEnd->time < newTime)
        {
            oldTime = fCurrentEnd;
            bLastActive = NiTrackSampling::SampleBool(oldTime, emitterKeys, activeType, activeCount,
                                                       &uiLastIndex, boolKeySize) != 0;
        }
        else
        {
            stopLoop = true;
        }
        ++iLoop;
    }
}
