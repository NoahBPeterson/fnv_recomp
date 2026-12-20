#include "../../../../include/BSFadeNode.h"
#include "../../../../include/NiFloatInterpController.h"
#include "../../../../include/NiFloatInterpolator.h"
#include "../../../../include/NiBlendFloatInterpolator.h"
#include "../../../../include/NiInterpolator.h"
#include "../../../../include/NiObject.h"
#include "../../../../include/NiSingleInterpController.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/StrArr.h"

// src/gamebryo2.2/corelibs/nianimation/nifloatinterpcontroller.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/nifloatinterpcontroller.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

extern "C" void __stdcall FUN_00a390a0(StrArr*);
extern "C" char* __cdecl NiViewerStrings_NiGetViewerString_Title(const char*);
extern "C" const char* const g_011f3ec8_arg1;

// @fnv 0x00a411c0
NiBlendInterpolator* NiFloatInterpController::GetBlendInterpolator(
    unsigned short, bool managerControlled, bool, float threshold, unsigned char size)
{
    return new NiBlendFloatInterpolator(managerControlled, threshold, size);
}

// PC slot 57 shares 0x00a3a710 with other float controllers.
bool NiFloatInterpController::ControlsTransform(NiInterpolator* interpolator, unsigned short) const
{
    return interpolator->IsFloatValueSupported();
}

// @fnv 0x00a576c0
// src: XBOX_PDB 0x00a576c0
// pdb: NiFloatInterpController::GetViewerStrings | NiFloatInterpController.obj | retail, upstream name already matches, high
// pdb params: pkStrings
void __stdcall NiFloatInterpController_GetViewerStrings(StrArr* pkStrings)
{
    FUN_00a390a0(pkStrings);
    char* pStr = NiViewerStrings_NiGetViewerString_Title(g_011f3ec8_arg1);
    unsigned int idx = pkStrings->m_usSize;
    unsigned int cnt = pkStrings->m_usMaxSize;
    if (idx >= cnt)
    {
        unsigned int extra = pkStrings->m_usGrowBy;
        pkStrings->SetSize(idx + extra);
    }
    pkStrings->SetAt(idx, pStr);
}

// Reads the controller's float value and constructs a pose interpolator.
// @fnv 0x00a575e0
NiInterpolator* NiFloatInterpController::GetInterpolatorAtIndex(unsigned short index)
{
    float value;
    UpdateFloatValue(&value);
    return new NiFloatInterpolator(value);
}

// Casts the interpolator, reads the controller value and sets the float pose.
// @fnv 0x00a57670
// pdb: NiFloatInterpController::SynchronizePoseInterpolator | NiFloatInterpController.obj | retail, object-file run extension, low
// pdb note: debug build links it to NiFloatInterpController::IsEqual
// pdb params: pkInterp, usIndex
// pdb locals: pkFloatInterp, fValue
void NiFloatInterpController::SetInterpolatorForTarget(NiInterpolator* interpolator, unsigned short index)
{
    auto* pose = interpolator ? static_cast<NiFloatInterpolator*>(interpolator->DynamicCast(&NiFloatInterpolator::ms_RTTI)) : nullptr;
    float value;
    UpdateFloatValue(&value);
    pose->SetFloatValue(value);
}

// @fnv 0x00a57630
// pdb: NiFloatInterpController::LinkObject | NiFloatInterpController.obj | debug, upstream name already matches, high
// pdb params: kStream
void NiFloatInterpController::LinkObject(NiStream& kStream)
{
    NiSingleInterpController::LinkObject(kStream);
}

// @fnv 0x00a57c70
// pdb: NiFloatInterpController::LoadBinary | NiFloatInterpController.obj | debug, upstream name already matches, high
// pdb params: kStream
void NiFloatInterpController::LoadBinary(NiStream& kStream)
{
    NiSingleInterpController::LoadBinary(kStream);
}
