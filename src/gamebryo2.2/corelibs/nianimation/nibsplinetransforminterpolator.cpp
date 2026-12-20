// PC tables 0109957C and 0109991C share channels 0/1/2 (translation, rotation, scale).
#define FNV64_NIPOINTER_INLINE_BODIES
#include "../../../../include/NiBSplineTransformInterpolator.h"
#include "../../../../include/NiTrackStream.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiViewerStrings.h"
#include <float.h>

// @fnv 0x00a50470
void NiBSplineTransformInterpolator::LoadBinary(NiStream& stream)
{
    NiBSplineInterpolator::LoadBinary(stream);
    m_kTransformValue.LoadBinary(stream);
    NiTrackStream::Read(stream, m_kTransCPHandle);
    NiTrackStream::Read(stream, m_kRotCPHandle);
    NiTrackStream::Read(stream, m_kScaleCPHandle);
}

// PC shared returns at A6A000 and B606E0.
unsigned short NiBSplineTransformInterpolator::GetChannelCount() const
{
    return 3;
}

bool NiBSplineTransformInterpolator::IsTransformValueSupported() const
{
    return true;
}

// Maps channel 0 to 3, 1 to 4 and 2 to 1, returning 0 for any other channel.
// @fnv 0x00a4fde0
// src: XBOX_PDB 0x00a4fde0
unsigned int NiBSplineTransformInterpolator::GetDimension(unsigned short usChannel) const
{
    switch (usChannel)
    {
    case 0:
        return 3;
    case 1:
        return 4;
    case 2:
        return 1;
    }
    return 0;
}

// Returns 3 for channels 0, 1 and 2, and 0 for any other channel value.
// @fnv 0x00a4fe20
// src: XBOX_PDB 0x00a4fe20
unsigned int NiBSplineTransformInterpolator::GetDegree(unsigned short usChannel) const
{
    switch (usChannel)
    {
    case 0:
        return 3;
    case 1:
        return 3;
    case 2:
        return 3;
    }
    return 0;
}

// Returns the stored handle for channel 0, 1 or 2 (translation, rotation, scale), or 0xffff for any other channel.
// @fnv 0x00a4fe50
unsigned int NiBSplineTransformInterpolator::GetChannelHandle(unsigned short usChannel) const
{
    switch (usChannel)
    {
    case 0:
        return m_kTransCPHandle;
    case 1:
        return m_kRotCPHandle;
    case 2:
        return m_kScaleCPHandle;
    }
    return 0xffff;
}

// Stores kControlHandle into the translation, rotation or scale control-point handle field selected by usChannel (0, 1 or 2).
// @fnv 0x00a4fe80
void NiBSplineTransformInterpolator::SetControlPointHandle(unsigned int kControlHandle, unsigned short usChannel)
{
    switch (usChannel)
    {
    case 0:
        m_kTransCPHandle = kControlHandle;
        break;
    case 1:
        m_kRotCPHandle = kControlHandle;
        break;
    case 2:
        m_kScaleCPHandle = kControlHandle;
        break;
    }
}

// @fnv 0x00a50090
bool NiBSplineTransformInterpolator::GetChannelPosed(unsigned short channel)
{
    if (channel >= 3 || vf56(channel))
        return false;
    if (channel == 0)
        return m_kTransformValue.m_kTranslate != -FLT_MAX;
    if (channel == 1)
        return m_kTransformValue.qy != -FLT_MAX;
    return m_kTransformValue.m_fScale != -FLT_MAX;
}

// @fnv 0x00a50110
NiObject* NiBSplineTransformInterpolator::MakeClone(CloningProcess& cloning)
{
    auto* dest = static_cast<NiBSplineTransformInterpolator*>(CreateObject());
    CopyMembers(dest, cloning);
    return dest;
}

// @fnv 0x00a50180
NiObject* __cdecl NiBSplineTransformInterpolator::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiBSplineTransformInterpolator));
    return storage ? new (storage) NiBSplineTransformInterpolator() : nullptr;
}

// @fnv 0x00a501b0
bool NiBSplineTransformInterpolator::IsEqual(NiObject* other) const
{
    if (!NiBSplineInterpolator::IsEqual(other))
        return false;
    const auto* rhs = static_cast<const NiBSplineTransformInterpolator*>(other);
    return m_kTransformValue == rhs->m_kTransformValue &&
           m_kTransCPHandle == rhs->m_kTransCPHandle &&
           m_kRotCPHandle == rhs->m_kRotCPHandle &&
           m_kScaleCPHandle == rhs->m_kScaleCPHandle;
}

// @fnv 0x00a50200
bool NiBSplineTransformInterpolator::UpdateTransform(float time, NiObjectNET*, NiQuatTransform& output)
{
    const bool cached = m_fLastTime == time;
    if (!cached)
    {
        float ratio = (time - m_fStartTime) / (m_fEndTime - m_fStartTime);
        float values[4];
        if (m_kTransCPHandle != 0xffff)
        {
            m_spData.m_pObject->CalculateSplineValue(ratio, values, 3, m_spBasisData.m_pObject, m_kTransCPHandle);
            m_kTransformValue.m_kTranslate = values[0];
            m_kTransformValue.y = values[1];
            m_kTransformValue.z = values[2];
        }
        if (m_kRotCPHandle != 0xffff)
        {
            m_spData.m_pObject->CalculateSplineValue(ratio, values, 4, m_spBasisData.m_pObject, m_kRotCPHandle);
            NiQuaternion quat(values[0], values[1], values[2], values[3]);
            quat.FastNormalize();
            m_kTransformValue.m_kRotate = quat.m_fW;
            m_kTransformValue.qy = quat.m_fX;
            m_kTransformValue.qz = quat.m_fY;
            m_kTransformValue.qw = quat.m_fZ;
        }
        if (m_kScaleCPHandle != 0xffff)
        {
            m_spData.m_pObject->CalculateSplineValue(ratio, values, 1, m_spBasisData.m_pObject, m_kScaleCPHandle);
            m_kTransformValue.m_fScale = values[0];
        }
    }
    if (&output != &m_kTransformValue)
        output = m_kTransformValue;
    if (m_kTransformValue.IsInvalid())
        return false;
    if (!cached)
        m_fLastTime = time;
    return true;
}

// @fnv 0x00a503e0
void NiBSplineTransformInterpolator::SaveBinary(NiStream& stream)
{
    NiBSplineInterpolator::SaveBinary(stream);
    m_kTransformValue.SaveBinary(&stream);
    NiTrackStream::Write(stream, m_kTransCPHandle);
    NiTrackStream::Write(stream, m_kRotCPHandle);
    NiTrackStream::Write(stream, m_kScaleCPHandle);
}

// @fnv 0x00a50500
void NiBSplineTransformInterpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiBSplineInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    m_kTransformValue.GetViewerStrings(strings);
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_kTransCPHandle", m_kTransCPHandle));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_kRotCPHandle", m_kRotCPHandle));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_kScaleCPHandle", m_kScaleCPHandle));
}

// @fnv 0x00a57fd0
void NiBSplineInterpolator::CopyMembers(NiBSplineInterpolator* dest, CloningProcess& cloning)
{
    NiObject::CopyMemberData(dest, cloning);
    dest->m_fEndTime = m_fEndTime;
    dest->m_fStartTime = m_fStartTime;
    dest->m_spData = m_spData;
    if (m_spBasisData)
        dest->m_spBasisData = static_cast<NiBSplineBasisData*>(m_spBasisData->CreateSharedClone(cloning));
}
