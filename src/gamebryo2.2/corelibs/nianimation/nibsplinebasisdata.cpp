// gamebryo2.2/corelibs/nianimation/nibsplinebasisdata.cpp: NiBSplineBasisData (10 functions)

#include "../../../../include/NiBSplineBasisData.h"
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

extern int DAT_01099d3c;

struct FUN_00a51ab0_base
{
    void NiBSplineInterpolator_ctor(int a1, int a3);
};

struct FUN_00a51ab0_cls : FUN_00a51ab0_base
{
    int m_vptr00;
    int unk04;
    int unk08;
    int unk0c;
    int unk10;
    int unk14;
    int unk18;
    float m_1c;
    float m_20;
    float m_24;
    float m_28;
    int m_2c;

    FUN_00a51ab0_cls* NiBSplineColorInterpolator_NiBSplineColorInterpolator(int pkData, int kColorACPHandle, int pkBasisData);
};

// Calls InitBase, sets the vtable pointer, zeroes four floats and stores a2 into m_2c, then returns this.
// @fnv 0x00a51ab0
// src: GAMEBRYO_LIB 0x00a51ab0
// pdb: NiBSplineColorInterpolator::NiBSplineColorInterpolator | NiBSplineColorInterpolator.obj | retail, upstream name already matches, high
// pdb params: pkData, kColorACPHandle, pkBasisData
FUN_00a51ab0_cls* FUN_00a51ab0_cls::NiBSplineColorInterpolator_NiBSplineColorInterpolator(int pkData, int kColorACPHandle, int pkBasisData)
{
    NiBSplineInterpolator_ctor(pkData, pkBasisData);
    m_vptr00 = (int)&DAT_01099d3c;
    *(volatile float*)&m_1c = 0.0f;
    m_20 = 0.0f;
    m_24 = 0.0f;
    m_28 = 0.0f;
    *(volatile int*)&m_2c = kColorACPHandle;
    return this;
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

extern int DAT_0109a2a4;
void* NiMalloc(unsigned int size);

struct FUN_00a54190_cls
{
    int m_vt;
    void* m_04;
    unsigned short m_08;
    unsigned short m_0a;
    unsigned short m_0c;
    unsigned short m_0e;
    FUN_00a54190_cls* UpdateState_00a54190(int n, short a2);
};

// Sets object fields and allocates 4 times m_08 bytes when m_08 is positive.
// @fnv 0x00a54190
// src: GUESS 0x00a54190 (confidence: low)
// pdb: NiTPrimitiveArray<NiTPrimitiveSet<NiNode *> *>::`scalar deleting destructor' | NiBSBoneLODController.obj | debug, object-file run extension, low
FUN_00a54190_cls* FUN_00a54190_cls::UpdateState_00a54190(int n, short a2)
{
    m_vt = (int)&DAT_0109a2a4;
    m_08 = n;
    m_0e = a2;
    m_0a = 0;
    m_0c = 0;
    if (m_08 > 0)
    {
        unsigned int sz = m_08;
        m_04 = NiMalloc(sz * 4);
    }
    else
    {
        m_04 = 0;
    }
    return this;
}
