// gamebryo2.2/corelibs/nianimation/nibsplinebasisdata.cpp: NiBSplineBasisData (10 functions)

#include "../../../../include/NiBSplineBasisData.h"
#include "../../../../include/NiBSplineColorInterpolator.h"
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiObject.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiViewerStrings.h"
#include <cstring>

template <class T> inline void NiBinaryStream::ReadScalar(T& value)
{
    unsigned int componentSize = sizeof(T);
    unsigned int bytesRead = m_pfnRead(this, &value, sizeof(T), &componentSize, 1);
    m_uiAbsoluteCurrentPos += bytesRead;
}

// Calls the base NiObject::LoadBinary, then reads a scalar from the stream into the basis data's field.
// @fnv 0x00a52c10
// pdb: NiBSplineBasisData::LoadBinary | NiBSplineBasisData.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiBSplineBasisData::LoadBinary(NiStream& kStream)
{
    NiObject::LoadBinary(kStream);
    kStream.m_pkIstr->ReadScalar(m_kBasisDegree3.m_iNumControlPoints);
}

// @fnv 0x00a52bb0
bool NiBSplineBasisData::IsEqual(NiObject* object) const
{
    return NiObject::IsEqual(object) && m_kBasisDegree3.m_iNumControlPoints ==
           static_cast<const NiBSplineBasisData*>(object)->m_kBasisDegree3.m_iNumControlPoints;
}

// @fnv 0x00a52be0
NiBSplineBasisData::~NiBSplineBasisData() = default;

// @fnv 0x00a52af0
const NiRTTI* NiBSplineBasisData::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a52c90
void NiBSplineBasisData::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObject::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
}

// @fnv 0x00a51ab0
// The PC initializes RGBA to transparent black but leaves m_kBasisHandle untouched.
NiBSplineColorInterpolator::NiBSplineColorInterpolator(NiBSplineData* data, unsigned handle, NiBSplineBasisData* basis)
    : NiBSplineInterpolator(data, basis), m_kColorAValue(0.0f, 0.0f, 0.0f, 0.0f), m_kColorACPHandle(handle)
{
}

// @fnv 0x00a52b00
NiObject* NiBSplineBasisData::MakeClone(CloningProcess& cloning)
{
    auto* result = static_cast<NiBSplineBasisData*>(CreateObject());
    NiObject::CopyMemberData(result, cloning);
    // The cache includes four weights which can be uninitialized before the first sample.
    std::memcpy(&result->m_kBasisDegree3, &m_kBasisDegree3, sizeof(m_kBasisDegree3));
    return result;
}

// @fnv 0x00a52b60
NiObject* __cdecl NiBSplineBasisData::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiBSplineBasisData));
    return storage ? new (storage) NiBSplineBasisData : nullptr;
}

template <class T> inline void WriteScalar(NiBinaryStream* pkOstr, const T& value)
{
    unsigned int componentSize = sizeof(T);
    unsigned int bytesWritten = pkOstr->m_pfnWrite(pkOstr, &value, sizeof(T), &componentSize, 1);
    pkOstr->m_uiAbsoluteCurrentPos += bytesWritten;
}
// Saves the base NiObject data and the BSplineBasis control point count to the given NiStream.
// @fnv 0x00a52c50
// pdb: NiBSplineBasisData::SaveBinary | NiBSplineBasisData.obj | retail, object-file gap fill, high
// pdb params: kStream
void NiBSplineBasisData::SaveBinary(NiStream& stream)
{
    NiObject::SaveBinary(stream);
    WriteScalar(stream.m_pkOstr, m_kBasisDegree3.m_iNumControlPoints);
}

// PC 00a54190 belongs to the bone slot array in nibonelodcontroller.cpp.
