// Gamebryo NiBSplineCompFloatInterpolator and the shared float spline constructor.
#include "../../../../include/NiBSplineCompFloatInterpolator.h"
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiMemObject.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiViewerStrings.h"
#include <float.h>

// @fnv 0x00a509f0
// The PC leaves m_fFloatValue untouched until a pose is loaded or evaluated.
NiBSplineFloatInterpolator::NiBSplineFloatInterpolator(NiBSplineData* data, unsigned handle, NiBSplineBasisData* basis)
    : NiBSplineInterpolator(data, basis), m_kFloatCPHandle(handle)
{
}

// Inlined in the PC factory and clone.
NiBSplineCompFloatInterpolator::NiBSplineCompFloatInterpolator()
{
    m_afCompScalars[0] = FLT_MAX;
    m_afCompScalars[1] = FLT_MAX;
}

// @fnv 0x00a51620
NiObject* __cdecl NiBSplineCompFloatInterpolator::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiBSplineCompFloatInterpolator));
    return storage ? new (storage) NiBSplineCompFloatInterpolator() : nullptr;
}

// @fnv 0x00a51520
const NiRTTI* NiBSplineCompFloatInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a515c0
NiObject* NiBSplineCompFloatInterpolator::MakeClone(CloningProcess& cloning)
{
    auto* dest = static_cast<NiBSplineCompFloatInterpolator*>(CreateObject());
    NiBSplineFloatInterpolator::CopyMembers(dest, cloning);
    dest->m_afCompScalars[0] = m_afCompScalars[0];
    dest->m_afCompScalars[1] = m_afCompScalars[1];
    return dest;
}

// @fnv 0x00a514e0
bool NiBSplineCompFloatInterpolator::IsEqual(NiObject* other) const
{
    if (!NiBSplineFloatInterpolator::IsEqual(other))
        return false;
    const auto* rhs = static_cast<const NiBSplineCompFloatInterpolator*>(other);
    return m_afCompScalars[0] == rhs->m_afCompScalars[0] && m_afCompScalars[1] == rhs->m_afCompScalars[1];
}

// @fnv 0x00a51660
void NiBSplineCompFloatInterpolator::LoadBinary(NiStream& stream)
{
    NiBSplineFloatInterpolator::LoadBinary(stream);
    auto* input = stream.m_pkIstr;
    unsigned int width = sizeof(float);
    const unsigned int bytes = input->m_pfnRead(input, m_afCompScalars, sizeof(m_afCompScalars), &width, 1);
    input->m_uiAbsoluteCurrentPos += bytes;
}

// @fnv 0x00a516a0
void NiBSplineCompFloatInterpolator::SaveBinary(NiStream& stream)
{
    NiBSplineFloatInterpolator::SaveBinary(stream);
    auto* output = stream.m_pkOstr;
    unsigned int width = sizeof(float);
    const unsigned int bytes = output->m_pfnWrite(output, m_afCompScalars, sizeof(m_afCompScalars), &width, 1);
    output->m_uiAbsoluteCurrentPos += bytes;
}

// @fnv 0x00a516e0
void NiBSplineCompFloatInterpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiBSplineFloatInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
}

// PC slot 60: shared true return at 00B606E0.
bool NiBSplineCompFloatInterpolator::IsCompressed() const
{
    return true;
}

// @fnv 0x00a51530
bool NiBSplineCompFloatInterpolator::UpdateFloat(float time, NiObjectNET*, float& value)
{
    if (m_fLastTime == time)
    {
        value = m_fFloatValue;
        return true;
    }
    if (m_kFloatCPHandle != 0xffff)
    {
        const float ratio = (time - m_fStartTime) / (m_fEndTime - m_fStartTime);
        m_spData.m_pObject->CalculateSplineValue(ratio, &m_fFloatValue, 1, m_spBasisData.m_pObject,
            m_kFloatCPHandle, m_afCompScalars[0], m_afCompScalars[1]);
    }
    value = m_fFloatValue;
    m_fLastTime = time;
    return true;
}

struct FUN_00a52d20_shell
{
    int* m_p;
    int __thiscall NiBoolInterpolator_GetKeys(int* uiNumKeys, int* eType, char* ucSize);
};

// @fnv 0x00a52d20
// src: COMMUNITY 0x00a52d20
// pdb: NiBoolInterpolator::GetKeys | NiPSysEmitterCtlr.obj | debug, upstream name already matches, high
// pdb params: uiNumKeys, eType, ucSize
int __thiscall FUN_00a52d20_shell::NiBoolInterpolator_GetKeys(int* uiNumKeys, int* eType, char* ucSize)
{
    int* p = *(int**)((char*)this + 0x10);
    if (p)
    {
        *uiNumKeys = *(int*)((char*)p + 8);
        *eType = *(int*)((char*)p + 0x10);
        *ucSize = *(char*)((char*)p + 0x14);
        return *(int*)((char*)p + 0xc);
    }
    *uiNumKeys = 0;
    *eType = 0;
    *ucSize = 0;
    return 0;
}
