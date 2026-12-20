
// NiFloatInterpolator constructor and binary loading for
// gamebryo2.2/corelibs/nianimation/nifloatinterpolator.cpp.
#include "../../../../include/NiFloatKey.h"
#include "nifloatinterpolator.h"
#include "../../../../include/NiFloatData.h"
#include <cstring>

// NOTE (matcher worker): the constructor below compiles byte-identically for
// its 57 bytes under /O2 /GS /EHsc /Gy except that MSVC 9 hoists the `fld`
// of the m_fFloatValue store above the argument load and pushes the vtable
// store below the matching `fstp`; no C++ spelling of the member-initializer
// list, assignment order or statement order tried here keeps MSVC 9 from
// emitting that pair in the original position (argument load, vtable store,
// fld/fstp). Its mark is intentionally left off because the canonical span of
// 0x00A3C340 (70 bytes, see task.json/covered_functions.json) also absorbs
// the seven INT3 bytes and the 6-byte GetRTTI at 0x00A3C380, which is absent
// from the function index, so no /Gy compilation can ever fill those 13
// bytes. Full evidence is in this unit's matcher checks.
NiFloatInterpolator::NiFloatInterpolator(NiFloatData* pkFloatData)
    : m_fFloatValue(-FLT_MAX), m_spFloatData(pkFloatData), m_uiLastIdx(0)
{}

// Loads the float value and a NiFloatData reference from the stream, releasing the old data and incrementing the new one's ref count.
// @fnv 0x00a3c800
// pdb: NiFloatInterpolator::LoadBinary | NiFloatInterpolator.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiFloatInterpolator::LoadBinary(NiStream& kStream)
{
    NiKeyBasedInterpolator::LoadBinary(kStream);

    NiBinaryStream* in = kStream.m_pkIstr;
    unsigned int size = sizeof(m_fFloatValue);
    in->m_uiAbsoluteCurrentPos += in->m_pfnRead(in, &m_fFloatValue, sizeof(m_fFloatValue), &size, 1);

    // FNV 2.2 NiPointer assignment order: release the old object before
    // retaining the new one (matches the original refcount sequence).
    NiFloatData* pkData = (NiFloatData*)kStream.DeserializeObject();
    if (m_spFloatData.m_pObject != pkData)
    {
        if (m_spFloatData.m_pObject)
            m_spFloatData.m_pObject->DecRefCount();
        m_spFloatData.m_pObject = pkData;
        if (m_spFloatData.m_pObject)
            m_spFloatData.m_pObject->IncRefCount();
    }
}

// @fnv 0x00a3c3c0
// src: COMMUNITY 0x00a3c3c0
// pdb: NiFloatInterpolator::GetKeyType | NiFloatInterpolator.obj | debug, upstream name already matches, high
// pdb params: usChannel
// pdb locals: uiNumKeys, ucSize, eType
int __fastcall NiFloatInterpolator_GetKeyType(void* thisPtr, int, unsigned short)
{
    void* pData = *(void**)((char*)thisPtr + 0x10);
    if (!pData)
        return 0;
    return *(int*)((char*)pData + 0x10);
}

// @fnv 0x00a3c3d0
// src: COMMUNITY 0x00a3c3d0
// pdb: NiFloatInterpolator::GetKeyStride | NiFloatInterpolator.obj | debug, upstream name already matches, high
// pdb params: usChannel
// pdb locals: uiNumKeys, ucSize, eType
unsigned char NiFloatInterpolator::GetColorKeySize(unsigned short) const
{
    const auto* data = m_spFloatData.m_pObject;
    return data ? data->m_ucKeySize : 0;
}

// The PC uses the same one-channel accessors as NiBoolInterpolator.
unsigned short NiFloatInterpolator::GetKeyChannelCount() const
{
    return 1;
}

bool NiFloatInterpolator::IsFloatValueSupported() const
{
    return true;
}

unsigned int NiFloatInterpolator::GetColorKeyCount(unsigned short) const
{
    const auto* data = m_spFloatData.m_pObject;
    return data ? data->m_uiNumKeys : 0;
}

NiAnimationKey* NiFloatInterpolator::GetChannelKeys(unsigned short) const
{
    const auto* data = m_spFloatData.m_pObject;
    return data ? reinterpret_cast<NiAnimationKey*>(data->m_pkKeys) : nullptr;
}

struct GlobalObjectO2_00a7b610
{
    int pad;
};
extern GlobalObjectO2_00a7b610 g_011f3738;

// @fnv 0x00a3c380
// src: COMMUNITY 0x00a3c380
const GlobalObjectO2_00a7b610* __cdecl NiFloatInterpolator_GetRTTI()
{
    return &g_011f3738;
}

struct FloatDataHelper : NiFloatData
{
    void FUN_00a3cc40(float a, float b);
};
struct FloatInterpView
{
    char pad[0x10];
    FloatDataHelper* m_spFloatData;
};

// If m_spFloatData is set, forwards the two float arguments to its FUN_00a3cc40 method.
// @fnv 0x00a3c540
// src: XBOX_PDB 0x00a3c540
// pdb: NiFloatInterpolator::GuaranteeTimeRange | NiFloatInterpolator.obj | debug, upstream name already matches, high
// pdb params: fStartTime, fEndTime
void __fastcall NiFloatInterpolator_GuaranteeTimeRange(FloatInterpView* self, int edx, float m_fStartTime, float m_fMaximumDistance)
{
    if (self->m_spFloatData)
        self->m_spFloatData->FUN_00a3cc40(m_fStartTime, m_fMaximumDistance);
}

// Releases the NiFloatData pointer at offset 0x10 if set, then stores value at offset 0xc.
// @fnv 0x00a3c500
// pdb: NiFloatInterpolator::SetPoseValue | NiFloatInterpolator.obj | debug, object-file gap fill, medium
// pdb params: fPoseValue
void NiFloatInterpolator::SetFloatValue(float value)
{
    if (NiFloatData* data = m_spFloatData.m_pObject)
    {
        data->DecRefCount();
        m_spFloatData.m_pObject = nullptr;
    }
    m_fFloatValue = value;
}

extern char DAT_01096f34;

extern void(__stdcall* FUN_00fdf1c0)(int);

struct S_00a3c340_Class
{
    void* unk00;
    int unk04;
    int unk08;
    float unk0c;
    void* unk10;
    int unk14;

    void FUN_00a3ca10();
    S_00a3c340_Class* Initialize(int arg);
};

// @fnv 0x00a3c340
// pdb: NiFloatInterpolator::NiFloatInterpolator | NiFloatInterpolator.obj | retail, call graph, medium
// pdb params: pkFloatData
S_00a3c340_Class* S_00a3c340_Class::Initialize(int arg)
{
    FUN_00a3ca10();

    unk00 = &DAT_01096f34;
    unk0c = NiInterpolator::INVALID_FLOAT;
    unk10 = (void*)arg;

    if (arg != 0)
    {
        FUN_00fdf1c0(arg + 4);
    }

    unk14 = 0;
    return this;
}

// NiFloatInterpolator::NiFloatInterpolator(float)
class FUN_00a3c390 : public NiKeyBasedInterpolator
{
  public:
    FUN_00a3c390(float fPoseValue);
    virtual ~FUN_00a3c390();

    float m_fFloatValue;
    NiPointer<NiFloatData> m_spFloatData;
    unsigned int m_uiLastKeyIndex;
};

// Constructs a float interpolator, initialising the pose value from the argument and clearing the float data pointer and the extra field.
// @fnv 0x00a3c390
// pdb: NiFloatInterpolator::NiFloatInterpolator | NiFloatInterpolator.obj | retail, call graph, medium
// pdb params: pkFloatData
FUN_00a3c390::FUN_00a3c390(float fPoseValue) : m_fFloatValue(fPoseValue), m_spFloatData(0), m_uiLastKeyIndex(0)
{}

namespace fnv_00a3c3f0 {

struct NiFloatInterpolatorShell_00a3c3f0 : NiFloatInterpolator
{
    unsigned char NiFloatInterpolator_GetChannelPosed(unsigned int usChannel) const;
};

// Returns 0 if m_spFloatData.m_pObject is set or m_fFloatValue equals NiInterpolator::INVALID_FLOAT, otherwise returns 1.
// @fnv 0x00a3c3f0
// src: GAMEBRYO_LIB 0x00a3c3f0
// pdb: NiFloatInterpolator::GetChannelPosed | NiFloatInterpolator.obj | debug, upstream name already matches, high
// pdb params: usChannel
unsigned char NiFloatInterpolatorShell_00a3c3f0::NiFloatInterpolator_GetChannelPosed(unsigned int usChannel) const
{
    if (m_spFloatData.m_pObject)
        return 0;
    if (m_fFloatValue == NiInterpolator::INVALID_FLOAT)
        return 0;
    return 1;
}
}  // namespace fnv_00a3c3f0

// Base equality operation absent from the shared key-based declaration.
struct KeyBasedInterpolatorEqualityOps : NiKeyBasedInterpolator
{
    unsigned char bhkCharacterProxy_IsEqual(const NiObject* other);
};
struct NiFloatInterpolatorEquality : NiFloatInterpolator
{
    bool NiFloatInterpolator_IsEqual(const NiObject* pkObject);
};
// @fnv 0x00a3c5e0
// src: XBOX_PDB 0x00a3c5e0
// pdb: NiFloatInterpolator::IsEqual | NiFloatInterpolator.obj | retail, upstream name already matches, high
// pdb params: pkObject
// pdb locals: pkDest
bool NiFloatInterpolatorEquality::NiFloatInterpolator_IsEqual(const NiObject* pkObject)
{
    if (!reinterpret_cast<KeyBasedInterpolatorEqualityOps*>(this)->bhkCharacterProxy_IsEqual(pkObject))
        return false;
    const NiFloatInterpolator* other = static_cast<const NiFloatInterpolator*>(pkObject);
    if (m_fFloatValue != other->m_fFloatValue)
        return false;
    if ((m_spFloatData.m_pObject && !other->m_spFloatData.m_pObject) ||
        (!m_spFloatData.m_pObject && other->m_spFloatData.m_pObject))
        return false;
    if (m_spFloatData.m_pObject)
    {
        NiFloatData& data = *this->m_spFloatData.m_pObject;
        NiFloatData* otherData = other->m_spFloatData.m_pObject;
        if (!data.IsEqual(otherData))
            return false;
    }
    return true;
}

// Additional float-data operations absent from the shared declaration.
class FloatDataRangeOps : public NiFloatData
{
  public:
    void NiFloatData_GetSequenceData(float m_fStartTime, float m_fMaximumDistance, NiPointer<NiFloatData>& spNewData) const throw();
};

class A3C640Interpolator
{
  public:
    int unk00;
    int unk04;
    int unk08;
    float m_fFloatValue;
    FloatDataRangeOps* m_spFloatData;
    unsigned int m_uiLastKeyIndex;

    A3C640Interpolator* NiInterpolator_GetSequenceInterpolator(float fStartTime, float fEndTime) const throw();
    void SetFloatData(NiFloatData* pkFloatData) throw();

    A3C640Interpolator* NiFloatInterpolator_GetSequenceInterpolator(float fStartTime, float fEndTime) const;
};

// @fnv 0x00a3c640
// src: XBOX_PDB 0x00a3c640
// pdb: NiFloatInterpolator::GetSequenceInterpolator | NiFloatInterpolator.obj | retail, upstream name already matches, high
// pdb params: fStartTime, fEndTime
// pdb locals: pkSeqInterp, spNewFloatData
A3C640Interpolator* A3C640Interpolator::NiFloatInterpolator_GetSequenceInterpolator(float fStartTime, float fEndTime) const
{
    A3C640Interpolator* pkSeqInterp = NiInterpolator_GetSequenceInterpolator(fStartTime, fEndTime);
    if (m_spFloatData && pkSeqInterp)
    {
        NiPointer<NiFloatData> spNewFloatData;
        m_spFloatData->NiFloatData_GetSequenceData(fStartTime, fEndTime, spNewFloatData);
        pkSeqInterp->SetFloatData(spNewFloatData);
        pkSeqInterp->m_uiLastKeyIndex = 0;
    }
    return pkSeqInterp;
}

// @fnv 0x00a3c6d0
// pdb: NiFloatInterpolator::Update | NiFloatInterpolator.obj | debug, object-file run extension, low
// pdb params: fTime, pkInterpTarget, fValue
// pdb locals: uiNumKeys, pkKeys, ucSize, eType
bool NiFloatInterpolator::UpdateFloat(float fTime, NiObjectNET*, float& fValue)
{
    if (m_fLastTime == fTime)
    {
        fValue = m_fFloatValue;
        return fValue != NiInterpolator::INVALID_FLOAT;
    }

    const auto* data = m_spFloatData.m_pObject;
    if (data && data->m_uiNumKeys)
        m_fFloatValue = NiFloatKey::InterpolatePosition(fTime, data->m_pkKeys, data->m_eType,
            data->m_uiNumKeys, m_uiLastIdx, data->m_ucKeySize);

    if (m_fFloatValue == NiInterpolator::INVALID_FLOAT)
        return false;

    fValue = m_fFloatValue;
    m_fLastTime = fTime;
    return true;
}

struct FUN_00a3c780_cls : NiFloatInterpolator
{
    void CopyBase(NiFloatInterpolator* dst, unsigned int uiArg);
    void NiFloatInterpolator_CopyMembers(NiFloatInterpolator* pkDest, unsigned int kCloning);
};

// @fnv 0x00a3c780
// src: GAMEBRYO_LIB 0x00a3c780
// pdb: NiFloatInterpolator::CopyMembers | NiFloatInterpolator.obj | debug, upstream name already matches, high
// pdb params: pkDest, kCloning
void FUN_00a3c780_cls::NiFloatInterpolator_CopyMembers(NiFloatInterpolator* pkDest, unsigned int kCloning)
{
    CopyBase(pkDest, kCloning);
    *(volatile float*)&pkDest->m_fFloatValue = m_fFloatValue;
    NiFloatData* pOld = *(NiFloatData* volatile*)&pkDest->m_spFloatData.m_pObject;
    if (pOld != m_spFloatData.m_pObject)
    {
        if (pOld)
        {
            pOld->DecRefCount();
        }
        NiFloatData* pNew = m_spFloatData.m_pObject;
        pkDest->m_spFloatData.m_pObject = pNew;
        if (pNew)
        {
            pNew->IncRefCount();
        }
    }
    pkDest->m_uiLastIdx = m_uiLastIdx;
}

// GetViewerStrings: base strings, then the class name, m_fFloatValue and m_spFloatData.

class C940StringArray
{
  public:
    virtual ~C940StringArray();
    void SetSize(unsigned int uiMaxSize);
    void SetAt(unsigned int uiIndex, char* const& pcElement);

    unsigned int SetAtGrow(unsigned int uiIndex, char* const& pcElement)
    {
        if (uiIndex >= m_usMaxSize)
            SetSize(uiIndex + m_usGrowBy);
        SetAt(uiIndex, pcElement);
        return uiIndex;
    }
    unsigned int Add(char* const& pcElement)
    {
        return SetAtGrow(m_usSize, pcElement);
    }

    char** m_pBase;
    unsigned short m_usMaxSize;
    unsigned short m_usSize;
    unsigned short m_usESize;
    unsigned short m_usGrowBy;
};

template <class T> class C940Pointer
{
  public:
    operator T*() const
    {
        return m_pObject;
    }

    T* m_pObject;
};


extern const char* g_pcC940ClassName;

char* __cdecl C940GetViewerString(const char* pcName);
char* __cdecl C940GetViewerString(const char* pcPrefix, float fValue);
char* __cdecl C940GetViewerString(const char* pcPrefix, void* pvValue);

class C940FloatInterpolator
{
  public:
    int unk00;
    int unk04;
    int unk08;
    float m_fFloatValue;
    C940Pointer<NiFloatData> m_spFloatData;

    void BaseGetViewerStrings(C940StringArray* pkStrings);
    void NiFloatInterpolator_GetViewerStrings(C940StringArray* pkStrings);
};

// Appends the base viewer strings plus the class name, m_fFloatValue and m_spFloatData entries to pkStrings.
// @fnv 0x00a3c940
// src: XBOX_PDB 0x00a3c940
// pdb: NiFloatInterpolator::GetViewerStrings | NiFloatInterpolator.obj | retail, string-set bridge, high
// pdb params: pkStrings
void C940FloatInterpolator::NiFloatInterpolator_GetViewerStrings(C940StringArray* pkStrings)
{
    BaseGetViewerStrings(pkStrings);
    pkStrings->Add(C940GetViewerString(g_pcC940ClassName));
    pkStrings->Add(C940GetViewerString("m_fFloatValue", m_fFloatValue));
    pkStrings->Add(C940GetViewerString("m_spFloatData", m_spFloatData));
}

// A3C5B0: stop on duplicate parent, otherwise register the referenced data.
bool NiFloatInterpolator::RegisterStreamables(NiStream& stream)
{
    if (!NiKeyBasedInterpolator::RegisterStreamables(stream))
        return false;
    if (NiFloatData* data = m_spFloatData.m_pObject)
        data->RegisterStreamables(stream);
    return true;
}

// @fnv 0x00a3c880
// pdb: NiFloatInterpolator::SaveBinary | NiFloatInterpolator.obj | retail, object-file gap fill, high
// pdb params: kStream
void NiFloatInterpolator::SaveBinary(NiStream& kStream)
{
    NiKeyBasedInterpolator::SaveBinary(kStream);
    NiBinaryStream* out = kStream.m_pkOstr;
    unsigned int size = sizeof(m_fFloatValue);
    out->m_uiAbsoluteCurrentPos += out->m_pfnWrite(out, &m_fFloatValue, sizeof(m_fFloatValue), &size, 1);
    kStream.SaveLinkID(m_spFloatData.m_pObject);
}

// When the key data is empty or collapsible, clears m_spFloatData and stores a float value in m_fFloatValue.
// @fnv 0x00a3c420
// pdb: NiFloatInterpolator::Collapse | NiFloatInterpolator.obj | debug, object-file gap fill, medium
// pdb locals: uiNumKeys, pkKeys, ucSize, eType, bCollapse, fValue, ui
void NiFloatInterpolator::Collapse()
{
    const auto* data = m_spFloatData.m_pObject;
    if (!data)
        return;
    if (data->m_uiNumKeys == 0)
    {
        SetFloatValue(INVALID_FLOAT);
        return;
    }

    // Every float-key format begins with time then value. Later fields and
    // the stride vary; never step through a derived array as base keys.
    const auto* keys = reinterpret_cast<const unsigned char*>(data->m_pkKeys);
    float first;
    std::memcpy(&first, keys + sizeof(float), sizeof(first));
    if (data->m_uiNumKeys > 1)
    {
        if (data->m_eType != NiAnimationKey::LINKEY && data->m_eType != NiAnimationKey::STEPKEY)
            return;
        for (unsigned i = 1; i < data->m_uiNumKeys; ++i)
        {
            float value;
            std::memcpy(&value, keys + i * data->m_ucKeySize + sizeof(float), sizeof(value));
            if (value != first)
                return;
        }
    }
    SetFloatValue(first);
}

void* __cdecl Object_DispatchCommandFour(unsigned int size);
class A3C8D0_Object : public NiKeyBasedInterpolator
{
  public:
    float m_0C;
    int m_10;
    NiPointer<NiObject> m_14;

    static void* operator new(unsigned int size)
    {
        return Object_DispatchCommandFour(size);
    }
    A3C8D0_Object() : m_0C(NiInterpolator::INVALID_FLOAT), m_10(0)
    {}
    virtual void vf00();
    virtual unsigned short GetKeyChannelCount() const;
    virtual unsigned int GetColorKeyCount(unsigned short) const;
    virtual void vf57();
    virtual void vf58();
    virtual NiAnimationKey* GetChannelKeys(unsigned short) const;
    virtual unsigned char GetColorKeySize(unsigned short) const;
    virtual void vf61(unsigned short);
};
struct A3C8D0_Owner
{
    void NiFloatInterpolator_CopyMembers(A3C8D0_Object* pkDest, int kCloning);
    A3C8D0_Object* CreateObject(int kCloning);
};
// Allocates an A3C8D0_Object, calls FUN_00a3c780 with the object and arg, and returns the object.
// @fnv 0x00a3c8d0
// pdb: NiFloatInterpolator::CreateClone | NiFloatInterpolator.obj | retail, object-file gap fill, high
// pdb params: kCloning
// pdb locals: pkObject
A3C8D0_Object* A3C8D0_Owner::CreateObject(int kCloning)
{
    A3C8D0_Object* object = new A3C8D0_Object;
    NiFloatInterpolator_CopyMembers(object, kCloning);
    return object;
}
