// gamebryo2.2/corelibs/nianimation/niinterpcontroller.cpp: NiInterpController and controller helpers (5 functions)

#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiControllerTypes.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiInterpController.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiTimeController.h"
#include "niinterpcontroller_decls.h"
#include <float.h>

// PC 01096324: the manager supplies the evaluation time, not the controller.
const float NiInterpController::INVALID_TIME = -FLT_MAX;

// @fnv 0x00a2f8c0
NiInterpController::NiInterpController() throw()
{
    m_uiObjectFlags &= ~MANAGERCONTROLLED_MASK;
}

NiInterpController::~NiInterpController() throw() = default;

// PC 0109632c slot 52: the base controller has no identifier.
const char* NiInterpController::GetControllerID() const
{
    return nullptr;
}

inline unsigned int NiBinaryStream::Read(void* buffer, unsigned int bytes)
{
    unsigned int size = 1;
    unsigned int count = m_pfnRead(this, buffer, bytes, &size, 1);
    m_uiAbsoluteCurrentPos += count;
    return count;
}

// @fnv 0x00a2f910
// pdb: NiInterpController::LoadBinary | NiInterpController.obj | retail, upstream name already matches, high
// pdb params: kStream
// pdb locals: bManagerControlled
void NiInterpController::LoadBinary(NiStream& kStream)
{
    NiTimeController::LoadBinary(kStream);
    if (kStream.m_uiNifFileVersion >= 0x0a010068 && kStream.m_uiNifFileVersion < 0x0a01006d)
    {
        unsigned char value;
        kStream.m_pkIstr->Read(&value, 1);
        if (value)
            m_uiObjectFlags |= 0x20;
        else
            m_uiObjectFlags &= ~0x20;
    }
}
// @fnv 0x00c9a6b0
// pdb: NiInterpController::LinkObject | NiInterpController.obj | debug, upstream name already matches, high
// pdb params: kStream
void NiInterpController::LinkObject(NiStream& kStream)
{
    NiTimeController::LinkObject(kStream);
}
// @fnv 0x00c9a6c0
void NiInterpControllerTriple::ResetTriple()
{
    f0 = -1.0f;
    float v = 0.0f / g_d100;
    f1 = v;
    f2 = v;
}

// @fnv 0x00a2f8f0
void NiInterpController::AdvanceControllerTime()
{
    if (!(m_uiObjectFlags & MANAGERCONTROLLED_MASK))
    {
        m_fLoKeyTime = 0.0f;
        m_fHiKeyTime = 0.0f;
    }
}

// @fnv 0x00a2f980
void NiInterpController::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiTimeController::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(NiControllerTypes::Interp.m_pcName));
    AppendViewerString(*strings, NiGetViewerString("IsManagerControlled", (m_uiObjectFlags & MANAGERCONTROLLED_MASK) != 0));
}
