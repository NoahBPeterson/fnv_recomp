#include "../../../../include/NiFloatKey.h"
#include "../../../../include/NiGeometry.h"
#include "../../../../include/NiGeometryData.h"
#include <cfloat>
#include "../../../../include/NiUVController.h"
#include "../../../../include/NiObject.h"
#include "../../../../include/NiUVData.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiUpdateData.h"
#include "../../../../include/StrArr.h"

// src/gamebryo2.2/corelibs/nianimation/niuvcontroller.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/niuvcontroller.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

static_assert(sizeof(void*) != 4 || (sizeof(NiUVData) == 0x4c && sizeof(NiUVController) == 0x50), "UV layout");
static_assert(sizeof(void*) != 4 || (offsetof(NiUVData, m_uiNumUOffsetKeys) == 8 &&
    offsetof(NiUVData, m_pkUOffsetKeys) == 12 && offsetof(NiUVData, m_eUOffsetType) == 16 &&
    offsetof(NiUVData, m_fLastUOffset) == 56 && offsetof(NiUVData, m_ucUOffsetSize) == 72 &&
    offsetof(NiUVController, m_uiLastUOffsetIdx) == 52), "UOffset layout");
static_assert(sizeof(void*) != 4 || (offsetof(NiUVData, m_uiNumVOffsetKeys) == 20 &&
    offsetof(NiUVData, m_pkVOffsetKeys) == 24 && offsetof(NiUVData, m_eVOffsetType) == 28 &&
    offsetof(NiUVData, m_fLastVOffset) == 60 && offsetof(NiUVData, m_ucVOffsetSize) == 73 &&
    offsetof(NiUVController, m_uiLastVOffsetIdx) == 60), "VOffset layout");
static_assert(sizeof(void*) != 4 || (offsetof(NiUVData, m_uiNumUTilingKeys) == 32 &&
    offsetof(NiUVData, m_pkUTilingKeys) == 36 && offsetof(NiUVData, m_eUTilingType) == 40 &&
    offsetof(NiUVData, m_fLastUTiling) == 64 && offsetof(NiUVData, m_ucUTilingSize) == 74 &&
    offsetof(NiUVController, m_uiLastUTilingIdx) == 56), "UTiling layout");
static_assert(sizeof(void*) != 4 || (offsetof(NiUVData, m_uiNumVTilingKeys) == 44 &&
    offsetof(NiUVData, m_pkVTilingKeys) == 48 && offsetof(NiUVData, m_eVTilingType) == 52 &&
    offsetof(NiUVData, m_fLastVTiling) == 68 && offsetof(NiUVData, m_ucVTilingSize) == 75 &&
    offsetof(NiUVController, m_uiLastVTilingIdx) == 64), "VTiling layout");

// @fnv 0x00a45a90
const unsigned char* NiUVController::GetUTilingKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const
{
    const NiUVData* data = m_spUVData.m_pObject;
    count = data ? data->m_uiNumUTilingKeys : 0;
    type = data ? static_cast<NiAnimationKey::KeyType>(data->m_eUTilingType) : NiAnimationKey::NOINTERP;
    stride = data ? data->m_ucUTilingSize : 0;
    return data ? data->m_pkUTilingKeys : nullptr;
}

extern int g_011f3f18;

// @fnv 0x00a45b30
// src: COMMUNITY 0x00a45b30
int* __cdecl NiUVController_GetRTTI()
{
    return &g_011f3f18;
}

// @fnv 0x00a459f0
const unsigned char* NiUVController::GetUOffsetKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const
{
    const NiUVData* data = m_spUVData.m_pObject;
    count = data ? data->m_uiNumUOffsetKeys : 0;
    type = data ? static_cast<NiAnimationKey::KeyType>(data->m_eUOffsetType) : NiAnimationKey::NOINTERP;
    stride = data ? data->m_ucUOffsetSize : 0;
    return data ? data->m_pkUOffsetKeys : nullptr;
}

// @fnv 0x00a45ae0
const unsigned char* NiUVController::GetVTilingKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const
{
    const NiUVData* data = m_spUVData.m_pObject;
    count = data ? data->m_uiNumVTilingKeys : 0;
    type = data ? static_cast<NiAnimationKey::KeyType>(data->m_eVTilingType) : NiAnimationKey::NOINTERP;
    stride = data ? data->m_ucVTilingSize : 0;
    return data ? data->m_pkVTilingKeys : nullptr;
}

// @fnv 0x00a45a40
const unsigned char* NiUVController::GetVOffsetKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const
{
    const NiUVData* data = m_spUVData.m_pObject;
    count = data ? data->m_uiNumVOffsetKeys : 0;
    type = data ? static_cast<NiAnimationKey::KeyType>(data->m_eVOffsetType) : NiAnimationKey::NOINTERP;
    stride = data ? data->m_ucVOffsetSize : 0;
    return data ? data->m_pkVOffsetKeys : nullptr;
}

void __cdecl _delete(void* p, unsigned int flags);


// Calls FUN_00a45b60, then if bit 0 of flags is set deletes this with size 0x50, and returns this.
// @fnv 0x00a46000
void* __thiscall NiUVController::DestroyIfFlagged(unsigned int flags)
{
    ProcessAndReturnValue_00a45b60();
    if (flags & 1)
        _delete(this, 0x50);
    return this;
}

struct MyOstr
{
    int _0;
    int _4;
    void* _8;
    int(__cdecl* _C)(MyOstr*, void*, unsigned int, unsigned int*, unsigned int);
    int Write(void* pBuf, unsigned int uiSize)
    {
        unsigned int ui = uiSize;
        int i = _C(this, pBuf, uiSize, &ui, 1);
        _4 += i;
        return i;
    }
};
struct MyStream
{
    virtual void f00();
    virtual void f01();
    virtual void f02();
    virtual void f03();
    virtual void f04();
    virtual void f05();
    virtual void f06();
    virtual void f07();
    virtual void f08();
    virtual void f09();
    virtual void f10();
    virtual void f11();
    virtual void SaveObject(void* p);
    char _004[0x24C];
    MyOstr* m_pBackingStream;
};
struct Base44
{
    void FUN_00a6d730(MyStream* kStream);
    void FUN_00a6d5e0(MyStreamWriter* kStream);
    bool RegisterStreamables(void* stream);
    void LinkObject(void* stream);
};

// Keep the stream argument opaque across the approved and working NiStream tags.
// @fnv 0x00a46070
void __fastcall SaveUVController(NiUVController* controller, void*, MyStream* kStream)
{
    ((Base44*)controller)->FUN_00a6d730(kStream);
    kStream->m_pBackingStream->Write(&controller->m_usTextureSet, 2);
    kStream->SaveObject(controller->m_spUVData.m_pObject);
}

struct BaseCall
{
    int Destroy();
    void FUN_00a6d830(StrArr*);
};
char* _FUN_00a7d330(const char*);

// @fnv 0x00a46150
// src: XBOX_PDB 0x00a46150
void NiUVController::GetViewerStrings_00a46150(StrArr* pStrArr)
{
    ((BaseCall*)this)->FUN_00a6d830(pStrArr);
    char* s = _FUN_00a7d330((const char*)g_011f3f18);
    unsigned int a = *(unsigned short*)((char*)pStrArr + 0xA);
    unsigned int b = *(unsigned short*)((char*)pStrArr + 8);
    if (a >= b)
    {
        unsigned int c = *(unsigned short*)((char*)pStrArr + 0xE);
        pStrArr->SetSize(c + a);
    }
    pStrArr->SetAt(a, s);
}

// @fnv 0x00a45970
// src: XBOX_PDB 0x00a45970
bool __thiscall NiUVController::RegisterStreamables_00a45970(void* stream)
{
    NiStream& kStream = *(NiStream*)stream;
    if (!((Base44*)this)->RegisterStreamables(stream))
        return false;
    NiUVData* pkUVData = m_spUVData.m_pObject;
    if (pkUVData)
        pkUVData->RegisterStreamables(kStream);
    return true;
}

// @fnv 0x00a45cf0
// src: XBOX_PDB 0x00a45cf0
void NiUVController::Update(NiUpdateData& update)
{
    if (!DontDoUpdate(update.fTime))
        m_bChanged = true;
}

extern "C" __declspec(dllimport) long __stdcall InterlockedIncrement(volatile long*);
extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(volatile long*);

// Replaces the UV data reference, clears the cached key indices, and updates the time bounds.
// @fnv 0x00a45fa0
// pdb: NiUVController::`scalar deleting destructor' | NiUVController.obj | retail, object-file run extension, low
// pdb note: debug build links it to NiUVController::LoadBinary
void __thiscall NiUVController::AssignRefObj(NiUVData* apRefObj)
{
    if (m_spUVData.m_pObject != apRefObj)
    {
        NiUVData* pOld = m_spUVData.m_pObject;
        if (pOld)
        {
            if (!InterlockedDecrement((volatile long*)&pOld->m_uiRefCount))
                pOld->DeleteThis();
        }
        m_spUVData.m_pObject = apRefObj;
        if (apRefObj)
            InterlockedIncrement((volatile long*)&apRefObj->m_uiRefCount);
    }
    m_uiLastUOffsetIdx = 0;
    m_uiLastVOffsetIdx = 0;
    m_uiLastUTilingIdx = 0;
    m_uiLastVTilingIdx = 0;
    ResetKeyTimeExtrema();
}

// Links the controller to the stream, replacing its UV data pointer with the stream's object and updating reference counts.
// @fnv 0x00a45910
// pdb: NiUVData::`scalar deleting destructor' | NiUVData.obj | debug, object-file run extension, low
void NiUVController::LinkUVData(void* stream)
{
    NiStream& kStream = *(NiStream*)stream;
    ((Base44*)this)->LinkObject(stream);
    NiUVData* pkData = (NiUVData*)kStream.GetLoadedObject();
    NiUVData* pOld = m_spUVData.m_pObject;
    if (pOld != pkData)
    {
        if (pOld)
        {
            if (InterlockedDecrement((volatile long*)&pOld->m_uiRefCount) == 0)
                pOld->DeleteThis();
        }
        m_spUVData.m_pObject = pkData;
        if (pkData)
            InterlockedIncrement((volatile long*)&pkData->m_uiRefCount);
    }
}

// @fnv 0x00a45b40
void NiUVController::SetTarget(NiObjectNET* target)
{
    NiUVData* data = m_spUVData.m_pObject;
    data->m_fLastUOffset = data->m_fLastVOffset = 0.0f;
    data->m_fLastUTiling = data->m_fLastVTiling = 1.0f;
    NiTimeController::SetTarget(target);
}

extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(volatile long*);

struct RefObject
{
    virtual void Acquire();
    virtual void ReleaseObject();
    volatile long refCount;

    void DecRefCount()
    {
        if (InterlockedDecrement(&refCount) == 0)
            ReleaseObject();
    }
};

struct SharedRef
{
    RefObject* ptr;
    ~SharedRef() throw()
    {
        if (ptr)
            ptr->DecRefCount();
    }
    void Reset()
    {
        if (ptr)
        {
            ptr->DecRefCount();
            ptr = 0;
        }
    }
};

extern int DAT_01098064;

extern "C" void _ReadWriteBarrier();
#pragma intrinsic(_ReadWriteBarrier)

// @fnv 0x00a45b60
// src: GUESS 0x00a45b60 (confidence: low)
int __thiscall NiUVController::ProcessAndReturnValue_00a45b60()
{
    *(void**)this = &DAT_01098064;
    SharedRef* owner = (SharedRef*)&m_spUVData;
    owner->Reset();
    // Preserve the separate member-destruction read used by the original destructor.
    _ReadWriteBarrier();
    owner->~SharedRef();
    return ((BaseCall*)this)->Destroy();
}

void* __cdecl Object_DispatchCommandFour(unsigned int size) throw();

// The construction adapter initializes this member after installing the vtable.
template <> inline NiPointer<NiUVData>::NiPointer()
{
}

// The header has no explicit constructor; keep its initialization here while
// inheriting all layout and member declarations from the shared class.
struct UVControllerConstruction : NiUVController
{
    static void* operator new(unsigned int size) throw()
    {
        return Object_DispatchCommandFour(size);
    }

    UVControllerConstruction() throw()
    {
        *(void**)this = &DAT_01098064;
        *(void* volatile*)&m_spUVData.m_pObject = 0;
        _ReadWriteBarrier();
        *(unsigned short volatile*)&m_usTextureSet = 0;
        m_uiLastUOffsetIdx = 0;
        m_uiLastVOffsetIdx = 0;
        m_uiLastUTilingIdx = 0;
        m_uiLastVTilingIdx = 0;
        m_bChanged = 0;
    }
};

// @fnv 0x00a45f50
// src: EXE 0x00a45f50
// pdb: NiUVController::CreateObject | NiUVController.obj | retail, upstream name already matches, high
// pdb locals: pkObject
NiUVController* __cdecl NiUVController_CreateObject() throw()
{
    NiUVController* p = new UVControllerConstruction;
    return p;
}

struct OutputWriter
{
    int reserved00;
    int writtenBytes;
    int(__cdecl* writeCallback)(OutputWriter*, void*, unsigned int, unsigned int*, unsigned int);
    int Write(void* bytes, unsigned int count)
    {
        unsigned int written = count;
        int result = writeCallback(this, bytes, count, &written, 1);
        writtenBytes += result;
        return result;
    }
};
struct MyStreamWriter : MyStream
{
    void ReadLinkID();
    OutputWriter* Output()
    {
        return *reinterpret_cast<OutputWriter**>(&_004[0x248]);
    }
};


// @fnv 0x00a46020
void NiUVController::WriteToStream(MyStreamWriter* stream)
{
    ((Base44*)this)->FUN_00a6d5e0(stream);
    stream->Output()->Write(&m_usTextureSet, sizeof(m_usTextureSet));
    stream->ReadLinkID();
}

// IsEqual: base comparison, then the type value and the (optional) child object must match.

template <> inline NiPointer<NiUVData>::operator NiUVData*() const
{
    return m_pObject;
}

struct UVControllerBaseComparison
{
    bool IsEqual(UVControllerBaseComparison* object);
};

inline bool operator==(const NiPointer<NiUVData>& pointer, const NiUVData* object)
{
    return pointer.m_pObject == object;
}

// @fnv 0x00a459a0
// pdb: NiUVController::IsEqual | NiUVController.obj | retail, upstream name already matches, high
// pdb params: pkObject
// pdb locals: pkCtrl
bool NiUVController::IsEqual(NiObject* pkObject) const
{
    NiUVController* pkOther = (NiUVController*)pkObject;
    if (!((UVControllerBaseComparison*)this)->IsEqual((UVControllerBaseComparison*)pkOther))
        return false;

    if (m_usTextureSet != pkOther->m_usTextureSet)
        return false;

    if ((m_spUVData == 0) != (pkOther->m_spUVData == 0))
        return false;

    if (m_spUVData && !static_cast<const NiObject*>((NiUVData*)m_spUVData)->IsEqual((NiUVData*)pkOther->m_spUVData))
        return false;

    return true;
}

struct CloneableObj
{
    void __thiscall FUN_00a6cfe0(void* pObject, unsigned int flags);
};


// Allocates a controller and copies its base state, key indices, texture set, and UV data.
// @fnv 0x00a460c0
unsigned int* __thiscall NiUVController::CloneUVData(unsigned int flags)
{
    NiUVController* pUVData = new UVControllerConstruction;

    ((CloneableObj*)this)->FUN_00a6cfe0(pUVData, flags);

    pUVData->m_uiLastUOffsetIdx = m_uiLastUOffsetIdx;
    pUVData->m_uiLastVOffsetIdx = m_uiLastVOffsetIdx;
    pUVData->m_uiLastUTilingIdx = m_uiLastUTilingIdx;
    pUVData->m_uiLastVTilingIdx = m_uiLastVTilingIdx;
    pUVData->m_usTextureSet = m_usTextureSet;

    if (m_spUVData.m_pObject)
    {
        pUVData->AssignRefObj(m_spUVData.m_pObject);
    }

    return reinterpret_cast<unsigned int*>(pUVData);
}


// Computes the time bounds from the first and last keys of each UV channel.
// @fnv 0x00a45bc0
// src: XBOX_PDB 0x00a45bc0
// pdb: NiUVController::ResetKeyTimeExtrema | NiUVController.obj | debug, upstream name already matches, high
// pdb locals: uiNumKeys, uiNumKeysM1, pkKeys, ucSize, eType
void __thiscall NiUVController::ResetKeyTimeExtrema()
{
    m_fLoKeyTime = FLT_MAX;
    m_fHiKeyTime = -FLT_MAX;
    NiUVData* pChan = m_spUVData.m_pObject;
    if (pChan)
    {
        float* pData = (float*)pChan->m_pkUOffsetKeys;
        int iCount = (int)pChan->m_uiNumUOffsetKeys;
        unsigned char s = pChan->m_ucUOffsetSize;
        if (pData)
        {
            if (pData[0] < 3.4028234663852886e+38)
                m_fLoKeyTime = pData[0];
            iCount -= 1;
            if (*(float*)((char*)pData + s * iCount) > -3.4028234663852886e+38)
                m_fHiKeyTime = *(float*)((char*)pData + s * iCount);
        }
    }
    pChan = m_spUVData.m_pObject;
    if (pChan)
    {
        float* pData = (float*)pChan->m_pkVOffsetKeys;
        int iCount = (int)pChan->m_uiNumVOffsetKeys;
        unsigned char s = pChan->m_ucVOffsetSize;
        if (pData)
        {
            if (pData[0] < m_fLoKeyTime)
                m_fLoKeyTime = pData[0];
            iCount -= 1;
            if (*(float*)((char*)pData + s * iCount) > m_fHiKeyTime)
                m_fHiKeyTime = *(float*)((char*)pData + s * iCount);
        }
    }
    pChan = m_spUVData.m_pObject;
    if (pChan)
    {
        float* pData = (float*)pChan->m_pkUTilingKeys;
        int iCount = (int)pChan->m_uiNumUTilingKeys;
        unsigned char s = pChan->m_ucUTilingSize;
        if (pData)
        {
            if (pData[0] < m_fLoKeyTime)
                m_fLoKeyTime = pData[0];
            iCount -= 1;
            if (*(float*)((char*)pData + s * iCount) > m_fHiKeyTime)
                m_fHiKeyTime = *(float*)((char*)pData + s * iCount);
        }
    }
    pChan = m_spUVData.m_pObject;
    if (pChan)
    {
        int iCount = (int)pChan->m_uiNumVTilingKeys;
        unsigned char s = pChan->m_ucVTilingSize;
        float* pData = (float*)pChan->m_pkVTilingKeys;
        if (pData)
        {
            if (pData[0] < m_fLoKeyTime)
                m_fLoKeyTime = pData[0];
            iCount -= 1;
            if (*(float*)((char*)pData + s * iCount) > m_fHiKeyTime)
                m_fHiKeyTime = *(float*)((char*)pData + s * iCount);
        }
    }
}

// Applies animated UV offset and tiling to the target geometry's texture coordinates when m_bChanged is set.
// @fnv 0x00a45d10
// pdb: NiUVController::OnPreDisplay | NiUVController.obj | retail, object-file run extension, low
// pdb locals: uiNumKeys, fUOffset, pkKeys, fVOffsetDiff, fVTilingDiff, fVOffset, fUTilingDiff, fVTiling, fUOffsetDiff, ucSize, kDiff, pkTargetData, fUTiling, pkTextureSet, eType, usNumPoints, i
void NiUVController::OnPreDisplay()
{
    if (!m_bChanged)
        return;

    NiGeometryData* pkData = static_cast<NiGeometry*>(m_pkTarget)->m_spModelData.m_pObject;
    if (m_usTextureSet >= (pkData->m_usDataFlags & NiGeometryData::TEXTURE_SET_MASK))
        return;

    float fAnimOffsetU, fAnimOffsetV, fAnimTilingU, fAnimTilingV;
    {
        unsigned int uiNumKeys;
        NiAnimationKey::KeyType eType;
        unsigned char ucSize;
        const unsigned char* pkKeys;

        fAnimOffsetU = 0.0f;
        pkKeys = GetUOffsetKeys(uiNumKeys, eType, ucSize);
        if (pkKeys)
            fAnimOffsetU = NiFloatKey::InterpolatePosition(m_fScaledTime, pkKeys,
                eType, uiNumKeys, m_uiLastUOffsetIdx, ucSize);

        fAnimOffsetV = 0.0f;
        pkKeys = GetVOffsetKeys(uiNumKeys, eType, ucSize);
        if (pkKeys)
            fAnimOffsetV = NiFloatKey::InterpolatePosition(m_fScaledTime, pkKeys,
                eType, uiNumKeys, m_uiLastVOffsetIdx, ucSize);

        fAnimTilingU = 1.0f;
        pkKeys = GetUTilingKeys(uiNumKeys, eType, ucSize);
        if (pkKeys)
            fAnimTilingU = NiFloatKey::InterpolatePosition(m_fScaledTime, pkKeys,
                eType, uiNumKeys, m_uiLastUTilingIdx, ucSize);

        fAnimTilingV = 1.0f;
        pkKeys = GetVTilingKeys(uiNumKeys, eType, ucSize);
        if (pkKeys)
            fAnimTilingV = NiFloatKey::InterpolatePosition(m_fScaledTime, pkKeys,
                eType, uiNumKeys, m_uiLastVTilingIdx, ucSize);
    }

    NiUVData* pkUV = m_spUVData.m_pObject;
    float fScaleU = fAnimTilingU / pkUV->m_fLastUTiling;
    float fPrevOffsetU = pkUV->m_fLastUOffset;
    float fScaleV = fAnimTilingV / pkUV->m_fLastVTiling;
    float fPrevOffsetV = pkUV->m_fLastVOffset;

    NiPoint2* pkTex = pkData->NiGeometryData_GetTextureSet(m_usTextureSet);

    float fDeltaU = fAnimOffsetU - fPrevOffsetU * fScaleU;
    float fDeltaV = fAnimOffsetV - fPrevOffsetV * fScaleV;
    NiPoint2 kTrans;
    kTrans.x = 0.5 * (1.0f - fScaleU) - fDeltaU;
    kTrans.y = 0.5 * (1.0f - fScaleV) + fDeltaV;

    unsigned short usVertexCount = pkData->m_usVertices;
    for (unsigned short i = 0; i < usVertexCount; i++)
    {
        pkTex[i].x = pkTex[i].x * fScaleU + kTrans.x;
        pkTex[i].y = pkTex[i].y * fScaleV + kTrans.y;
    }

    pkUV->m_fLastUOffset = fAnimOffsetU;
    pkUV->m_fLastVOffset = fAnimOffsetV;
    pkUV->m_fLastUTiling = fAnimTilingU;
    pkUV->m_fLastVTiling = fAnimTilingV;

    pkData->SetDirtyFlags(8);
    m_bChanged = false;
}
