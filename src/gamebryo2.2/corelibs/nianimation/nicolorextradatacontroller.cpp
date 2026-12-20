#include "../../../../include/BSFadeNode.h"
#include "../../../../include/NiColorExtraData.h"
#include "../../../../include/NiColorExtraDataController.h"
#include "../../../../include/NiObject.h"
#include "../../../../include/NiColorInterpolator.h"
#include "../../../../include/NiInterpolator.h"
#include "../../../../include/NiColorA.h"
#include "../../../../include/StrArr.h"
#include "../../../../include/NiUpdateData.h"

// src/gamebryo2.2/corelibs/nianimation/nicolorextradatacontroller.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/nicolorextradatacontroller.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

extern "C"
{
    extern void* g_011f3fdc;
}

// @fnv 0x00a4fb00
// src: COMMUNITY 0x00a4fb00
void* __cdecl NiColorExtraDataController_GetRTTI()
{
    return &g_011f3fdc;
}

extern "C" void __cdecl FUN_00a572d0(void);
extern "C" void __cdecl __Dummy_00b6fef0(void* p, int size);

// The shared controller has no deleting-destructor helper declaration.
// An unused EDX argument preserves its ECX receiver and stack arguments.
// @fnv 0x00a4fb10
// pdb: NiColorExtraDataController::NiColorExtraDataController | NiColorExtraDataController.obj | debug, object-file run extension, low
void* __fastcall FUN_00a4fb10(NiColorExtraDataController* self, void*, int aiFlags)
{
    FUN_00a572d0();
    if (aiFlags & 1)
    {
        __Dummy_00b6fef0(self, 0x40);
    }
    return self;
}

int* __fastcall InitTimeController(int* p);

extern int DAT_0109947c;

// Allocates a 0x40-byte BSFadeNode, initialises it via InitTimeController, sets its vtable to DAT_0109947c, and returns it (or null on allocation failure).
// @fnv 0x00a4fac0
// src: EXE 0x00a4fac0
// pdb: NiColorExtraDataController::CreateObject | NiColorExtraDataController.obj | retail, upstream name already matches, high
// pdb locals: pkObject
void* __cdecl NiColorExtraDataController_CreateObject()
{
    void* mem = BSFadeNode::operator new(0x40);
    if (mem)
    {
        int* p = InitTimeController((int*)mem);
        *(int**)(int*)mem = &DAT_0109947c;
        return mem;
    }
    return 0;
}

struct Holder_00a55f80
{
    void* __thiscall FUN_00a55f80(int, float, int);
};
// @fnv 0x00a4fa70
// src: XBOX_PDB 0x00a4fa70
// pdb: NiColorExtraDataController::CreateBlendInterpolator | NiColorExtraDataController.obj | retail, upstream name already matches, high
// pdb params: usIndex, bManagerControlled, bAccumulateAnimations, fWeightThreshold, ucArraySize
void* __stdcall NiColorExtraDataController_CreateBlendInterpolator(int usIndex, int bManagerControlled, int bAccumulateAnimations, float fWeightThreshold, int ucArraySize)
{
    void* p = BSFadeNode::operator new(0x44);
    if (p)
        return ((Holder_00a55f80*)p)->FUN_00a55f80(bManagerControlled, fWeightThreshold, ucArraySize);
    return 0;
}

// @fnv 0x00a4fb30
// src: XBOX_PDB 0x00a4fb30
// pdb: NiColorExtraDataController::CreatePoseInterpolator | NiColorExtraDataController.obj | retail, upstream name already matches, high
// pdb params: usIndex
void* __thiscall NiColorExtraDataController::CreatePoseInterpolator(unsigned short usIndex)
{
    void* storage = NiMemObject::operator new(sizeof(NiColorInterpolator));
    if (!storage)
        return nullptr;
    return new (storage) NiColorInterpolator(static_cast<NiColorExtraData*>(m_spExtraData.m_pObject)->m_kColorA);
}

// @fnv 0x00a4fc90
// src: XBOX_PDB 0x00a4fc90
// pdb: NiColorExtraDataController::SynchronizePoseInterpolator | NiColorExtraDataController.obj | retail, upstream name already matches, high
// pdb params: pkInterp, usIndex
// pdb locals: pkColorInterp
void NiColorExtraDataController::SynchronizePoseInterpolator(NiInterpolator* pkInterp, unsigned short usIndex)
{
    NiColorInterpolator* pkColorInterp;
    if (!pkInterp)
        pkColorInterp = 0;
    else
        pkColorInterp = static_cast<NiColorInterpolator*>(pkInterp->DynamicCast(&NiColorInterpolator::ms_RTTI));
    pkColorInterp->SetColorValue(static_cast<NiColorExtraData*>(m_spExtraData.m_pObject)->m_kColorA);
}


struct Base57420
{
    void __thiscall FUN_00a57420(StrArr*);
};
char* __cdecl _FUN_00a7d330(const char*);
// Appends the string returned by _FUN_00a7d330(g_011f3fdc) to pkStrings, growing the array if its size has reached its allocation.
// @fnv 0x00a4fd90
// pdb: NiColorExtraDataController::GetViewerStrings | NiColorExtraDataController.obj | retail, object-file run extension, low
// pdb params: pkStrings
void __thiscall NiColorExtraDataController::AppendString(StrArr* pkStrings)
{
    reinterpret_cast<Base57420*>(this)->FUN_00a57420(pkStrings);
    char* pcString = _FUN_00a7d330((const char*)g_011f3fdc);
    unsigned int uiIndex = pkStrings->m_usSize;
    if (uiIndex >= pkStrings->m_usMaxSize)
        pkStrings->SetSize(uiIndex + pkStrings->m_usGrowBy);
    pkStrings->SetAt(uiIndex, pcString);
}

// A4FAA0 invokes NiInterpolator slot 45 (+0xb4 on Win32).
// @fnv 0x00a4faa0
// src: XBOX_PDB 0x00a4faa0
// pdb: NiColorExtraDataController::InterpolatorIsCorrectType | NiColorExtraDataController.obj | debug, upstream name already matches, high
// pdb params: pkInterpolator, usIndex
bool __stdcall NiColorExtraDataController_InterpolatorIsCorrectType(NiInterpolator* pkInterpolator, unsigned short usIndex)
{
    return pkInterpolator->IsColorAValueSupported();
}

void* __cdecl Object_DispatchCommandFour(unsigned int size);
extern int DAT_0109947c;

extern "C" void FUN_00c312f0();

// Allocates a 0x40-byte object, initialises it with InitTimeController and a vtable, then calls FUN_00c312f0 with arg and returns it.
// @fnv 0x00a4fb80
// pdb: NiColorExtraDataController::CreateClone | NiColorExtraDataController.obj | retail, object-file run extension, low
// pdb params: kCloning
// pdb locals: pkObject
NiColorExtraDataController* __fastcall CreateObject(NiColorExtraDataController* self, void*, unsigned int arg)
{
    NiColorExtraDataController* p = (NiColorExtraDataController*)Object_DispatchCommandFour(0x40);
    if (p != 0)
    {
        InitTimeController((int*)p);
        *reinterpret_cast<void**>(p) = (void*)&DAT_0109947c;
    }
    else
    {
        p = 0;
    }
    typedef void (__thiscall *CopyMemberData)(NiColorExtraDataController*, NiColorExtraDataController*, unsigned int);
    reinterpret_cast<CopyMemberData>(&FUN_00c312f0)(self, p, arg);
    return p;
}

extern const float NiInterpController_INVALID_TIME; // src: XBOX_RETAIL_PDB 0x01096324 (old: DAT_01096324/INVALID_TIME_A4F/g_fInvalidTimeBC3/kInvalidTime)

// Keep the update entry point local until the shared controller declares it.
// @fnv 0x00a4fce0
// pdb: NiColorExtraDataController::Update | NiColorExtraDataController.obj | retail, object-file run extension, low
// pdb params: UpdateData
// pdb locals: kValue
void __fastcall UpdateColorController(NiColorExtraDataController* self, void*, NiUpdateData& kUpdateData)
{
    if ((bool)(((self->m_uiObjectFlags & 0x0020) >> 5) & 1))
    {
        self->m_fScaledTime = NiInterpController_INVALID_TIME;
    }
    else if (self->AdvanceController(kUpdateData.fTime) &&
             (!self->m_spInterpolator.m_pObject || !self->m_spInterpolator.m_pObject->AlwaysUpdate()))
    {
        return;
    }

    if (self->m_spInterpolator.m_pObject)
    {
        NiColorA kColor;
        if (self->m_spInterpolator.m_pObject->UpdateColorA(self->m_fScaledTime, self->m_pkTarget, *reinterpret_cast<NiColorA*>(&kColor)))
        {
            if (self->m_spExtraData.m_pObject)
                static_cast<NiColorExtraData*>(self->m_spExtraData.m_pObject)->SetColor(*reinterpret_cast<NiColorA*>(&kColor));
        }
    }
}

extern "C" void __cdecl IsEquivalent();

// @fnv 0x00a4faf0
// src: XBOX_PDB 0x00a4faf0
// pdb: NiColorExtraDataController::IsEqual | NiColorExtraDataController.obj | debug, upstream name already matches, high
// pdb params: pkObject
void __cdecl NiColorExtraDataController_IsEqual()
{
    IsEquivalent();
}
