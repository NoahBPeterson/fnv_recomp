// gamebryo2.2/corelibs/nimain/niobjectnet.cpp: NiObjectNET, ShortArray, MorphTarget, bhkSphereShape and more (26 functions)

#define FNV64_NIPOINTER_INLINE_BODIES
#include <stddef.h>
#include <limits.h>
#include "../../../../include/NiCloningProcess.h"
#include "fnv_native_allocator.h"
#include <string.h>

#include "../../../../include/NiFixedString.h"
#include "../../../../include/NiGlobalStringTable.h"
#include "NiRefObject_inline.h"

#include "niobjectnet_decls.h"
#include "../../../../include/NiNode.h"

#include "../../../../include/BSFadeNode.h"
#include "../../../../include/MemoryManager.h"
#include "../../../../include/NiExtraData.h"
#include <cstdint>

extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(volatile long*);
extern char* _EmptyFS;


inline NiFixedString::operator const char*() const
{
    return m_kHandle;
}


// @fnv 0x00a5bba0
// src: XBOX_RETAIL_PDB 0x00a5bba0
// pdb: NiObjectNET::SetExtraDataSize | NiObjectNET.obj | retail, object-file run extension, high
// pdb params: usSize
// pdb locals: uiDestSize, ppkNewExtra
bool NiObjectNET::SetExtraDataSize(unsigned short usSize)
{
    if (usSize == 0)
        return false;

    EnterCriticalSection(&g_NiObjectNETExtraDataLock);

    if (m_usMaxSize == 0)
    {
        m_usMaxSize = usSize;
        m_ppkExtra = (NiExtraData**)_NiMalloc(usSize * sizeof(NiExtraData*));
        m_usExtraDataSize = 0;
        LeaveCriticalSection(&g_NiObjectNETExtraDataLock);
        return true;
    }

    m_usMaxSize = usSize;
    NiExtraData** pNewExtraData = (NiExtraData**)_NiMalloc(usSize * sizeof(NiExtraData*));
    fnv_zlib_memcpy(pNewExtraData, m_ppkExtra, m_usExtraDataSize * sizeof(NiExtraData*));
    NiFree(m_ppkExtra);
    m_ppkExtra = pNewExtraData;
    LeaveCriticalSection(&g_NiObjectNETExtraDataLock);
    return true;
}

// @fnv 0x00a5c080
// pdb: NiObjectNET::LoadBinary | NiObjectNET.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiObjectNET::LoadBinary(NiStream& kStream)
{
    NiObject::LoadBinary(kStream);

    if (kStream.m_uiNifFileVersion < 0x14010001)
        kStream.ReadFixedString(m_kName);
    else
        kStream.ReadStringTableEntry(m_kName);

    if (kStream.m_uiNifFileVersion < 0x0500000B)
    {
        kStream.ResetStreamState();
        kStream.ResetStreamState();
    }
    else
    {
        kStream.ReadMultipleLinkIDs();
        kStream.ResetStreamState();
    }
}

#pragma optimize("", off)
// @fnv 0x0043b480
// pdb: NiNode::GetArrayCount | ModelLoader.obj | debug, call graph, medium
unsigned int NiNode::GetNumChildren()
{
    return m_kChildren.GetSize();
}
#pragma optimize("", on)

// PC 0x00a5b8f0: shared scene ProcessClone lives in fnv_native_objectnet_stream.inl.

// Links the object's extra data list and time controller from the stream, handling both legacy and current stream versions.
// @fnv 0x00a5c0e0
// pdb: NiObjectNET::LinkObject | NiObjectNET.obj | retail, upstream name already matches, high
// pdb params: kStream
// pdb locals: uiSize, i, pkNewExtra
void NiObjectNET::LinkObject(NiStream& kStream)
{
    NiObject::LinkObject(kStream);

    if (kStream.m_uiNifFileVersion < 0x0500000B)
    {
        m_ppkExtra = (NiExtraData**)kStream.GetLoadedObject();
    }
    else
    {
        unsigned int ItemUpdateArray = kStream.GetLinkID();
        SetExtraDataSize((unsigned short)ItemUpdateArray);

        while (ItemUpdateArray > 0)
        {
            AddExtraData((NiExtraData*)kStream.GetLoadedObject());
            --ItemUpdateArray;
        }
    }

    NiTimeController* pController = (NiTimeController*)kStream.GetLoadedObject();
    if (m_spControllers != pController)
    {
        if (m_spControllers)
            m_spControllers->DecRefCount();

        m_spControllers = pController;

        if (m_spControllers)
            m_spControllers->IncRefCount();
    }
}

// The morph-target accessor sharing the PC assignment body has its own
// implementation in nimorphdata_noehsc_variant.cpp.
#include "../../../../include/NiControllerChain.inl"

#pragma optimize("", off)
// Increments DAT_01268280 and passes the radius, converted via FUN_004a3e90 when convert is set, to FUN_0056ea00.
// @fnv 0x0056e950
// pdb: bhkSphereShape::bhkSphereShape | TESObjectREFR.obj | retail, call graph, high
bhkSphereShape::bhkSphereShape(float afRadius, bool abBS)
{
    DAT_01268280 = DAT_01268280 + 1;
    bhkSphereShape_Init(abBS ? NI2HK_004a3e90(afRadius) : afRadius);
}
#pragma optimize("", on)


// Looks up extra data by name on the target NiAVObject and updates the cached reference, adjusting ref counts when it changes.
// @fnv 0x00a57240
// pdb: NiExtraDataController::GetExtraDataPointerFromName | NiExtraDataController.obj | debug, call graph, medium
void NiObjectNET::RefreshExtraData()
{
    NiAVObject* target = *(NiAVObject**)((char*)this + 0x2c);
    NiFixedString& name = *(NiFixedString*)((char*)this + 0x38);
    NiExtraData*& cached = *(NiExtraData**)((char*)this + 0x3c);
    NiExtraData* data = target->GetExtraData(name);
    if (cached != data)
    {
        if (cached)
            cached->DecRefCount();
        cached = data;
        if (cached)
            cached->IncRefCount();
    }
}

extern NiFixedString EmptyFS;

// @fnv 0x00a5b950
void __fastcall AssignFixedString(char* pThis, int, char** ppkName)
{
    char* pcNewName = *ppkName;
    if (*reinterpret_cast<char**>(pThis + 8) != pcNewName)
    {
        if (pcNewName != *reinterpret_cast<char**>(&EmptyFS))
            InterlockedIncrement(reinterpret_cast<volatile long*>(pcNewName - 8));
        char* pcOldName = *reinterpret_cast<char**>(pThis + 8);
        if (pcOldName != *reinterpret_cast<char**>(&EmptyFS))
            InterlockedDecrement(reinterpret_cast<volatile long*>(pcOldName - 8));
        *reinterpret_cast<char**>(pThis + 8) = pcNewName;
    }
}

struct FUN_00a5bfa0_shell : public NiObjectNET
{
    void ClearExtraData();
};

extern "C" __declspec(dllimport) void __stdcall EnterCriticalSection(void*);
extern "C" __declspec(dllimport) void __stdcall LeaveCriticalSection(void*);

struct NiExtraDataDeleteProxy : public NiObjectNET
{
    void DeleteExtraData(unsigned short);
};

// Under the extra-data lock, deletes all extra data entries, frees the extra data array, and resets the count and max size.
// @fnv 0x00a5bfa0
// pdb: NiObjectNET::RemoveAllExtraData | NiObjectNET.obj | retail, call graph (shared callers), medium
// pdb locals: i
void FUN_00a5bfa0_shell::ClearExtraData()
{
    EnterCriticalSection(&g_NiObjectNETExtraDataLock);
    for (short i = static_cast<short>(m_usExtraDataSize) - 1; i >= 0; --i)
    {
        reinterpret_cast<NiExtraDataDeleteProxy*>(this)->DeleteExtraData(static_cast<unsigned short>(i));
    }
    NiFree(m_ppkExtra);
    m_ppkExtra = 0;
    m_usMaxSize = 0;
    m_usExtraDataSize = 0;
    LeaveCriticalSection(&g_NiObjectNETExtraDataLock);
}

extern int DAT_0109b23c;

// @fnv 0x00a5c760
// src: GUESS 0x00a5c760 (confidence: low)
void __fastcall Object_UpdateFields_00a5c760(void** pThis)
{
    *pThis = &DAT_0109b23c;
    NiFree(pThis[1]);
}

extern char const* const g_011f3e6c_arg1;
// @fnv 0x00a57290
// src: COMMUNITY 0x00a57290
char const* const* __cdecl NiExtraDataController_GetRTTI()
{
    return &g_011f3e6c_arg1;
}

struct VStream
{
    virtual void s0();
    virtual void s1();
    virtual void s2();
    virtual void s3();
    virtual void s4();
    virtual void s5();
    virtual void s6();
    virtual void s7();
    virtual bool RegisterFixedString(NiFixedString*);
};
struct VExtra
{
    virtual void s0();
    virtual void s1();
    virtual void s2();
    virtual void s3();
    virtual void s4();
    virtual void s5();
    virtual void s6();
    virtual void s7();
    virtual void s8();
    virtual void s9();
    virtual void s10();
    virtual void s11();
    virtual void s12();
    virtual void s13();
    virtual void s14();
    virtual void s15();
    virtual void s16();
    virtual void s17();
    virtual void s18();
    virtual void s19();
    virtual void s20();
    virtual void RegisterStreamables(VStream*);
    virtual void t0();
    virtual void t1();
    virtual void t2();
    virtual void t3();
    virtual void t4();
    virtual void t5();
    virtual void t6();
    virtual void t7();
    virtual void t8();
    virtual void t9();
    virtual void t10();
    virtual void t11();
    virtual void t12();
    virtual bool IsGeometryController();
};
struct NiObjectBase
{
    bool RegisterStreamables(NiStream*);
};
// @fnv 0x00a5c180
// src: XBOX_PDB 0x00a5c180
// pdb: NiObjectNET::RegisterStreamables | NiObjectNET.obj | retail, upstream name already matches, high
// pdb params: kStream
// pdb locals: i, pkExtra
bool __fastcall NiObjectNET_RegisterStreamables(void* thisp, int, NiStream* kStream)
{
    char* self = reinterpret_cast<char*>(thisp);
    VStream* stream = reinterpret_cast<VStream*>(kStream);
    if (!reinterpret_cast<NiObjectBase*>(thisp)->RegisterStreamables(kStream))
        return false;
    if (!stream->RegisterFixedString(reinterpret_cast<NiFixedString*>(self + 8)))
        return false;
    for (unsigned short i = 0; i < *reinterpret_cast<unsigned short*>(self + 0x14); i++)
    {
        VExtra* pkExtra = (*reinterpret_cast<VExtra***>(self + 0x10))[i];
        if (pkExtra && pkExtra->IsGeometryController())
            pkExtra->RegisterStreamables(stream);
    }
    VExtra* pController = *reinterpret_cast<VExtra**>(self + 0xc);
    if (pController)
        pController->RegisterStreamables(stream);
    return true;
}

namespace fnv_00a5c5b0 {
struct VExtra
{
    virtual void a0();
    virtual void a1();
    virtual void a2();
    virtual void a3();
    virtual void a4();
    virtual void a5();
    virtual void a6();
    virtual void a7();
    virtual void a8();
    virtual void a9();
    virtual void a10();
    virtual void a11();
    virtual void a12();
    virtual void a13();
    virtual void a14();
    virtual void a15();
    virtual void a16();
    virtual void a17();
    virtual void a18();
    virtual void a19();
    virtual void a20();
    virtual void a21();
    virtual void a22();
    virtual void a23();
    virtual void a24();
    virtual void a25();
    virtual void a26();
    virtual void a27();
    virtual void a28();
    virtual void a29();
    virtual void a30();
    virtual void a31();
    virtual void a32();
    virtual void a33();
    virtual void a34();
    virtual bool IsGeometryController();
};
struct VCtrl
{
    virtual void b0();
    virtual void b1();
    virtual void b2();
    virtual void b3();
    virtual void b4();
    virtual void b5();
    virtual void b6();
    virtual void b7();
    virtual void b8();
    virtual void b9();
    virtual void b10();
    virtual void b11();
    virtual void b12();
    virtual void b13();
    virtual void b14();
    virtual void b15();
    virtual void b16();
    virtual void b17();
    virtual void b18();
    virtual void b19();
    virtual void b20();
    virtual void b21();
    virtual void b22();
    virtual void b23();
    virtual void b24();
    virtual void b25();
    virtual void b26();
    virtual void b27();
    virtual void b28();
    virtual void b29();
    virtual void b30();
    virtual void b31();
    virtual void b32();
    virtual void b33();
    virtual void b34();
    virtual void b35();
    virtual void b36();
    virtual void b37();
    virtual void b38();
    virtual void b39();
    virtual void b40();
    virtual void b41();
    virtual void b42();
    virtual bool IsStreamableC();
    char pad[0x2c - 0];
    VCtrl* next;
};
struct VOut
{
    char p0[4];
    unsigned int pos;
    char p1[4];
    unsigned int(__cdecl* write)(VOut*, void*, unsigned int, const unsigned int&, unsigned int);
};
struct VStream
{
    virtual void c0();
    virtual void c1();
    virtual void c2();
    virtual void c3();
    virtual void c4();
    virtual void c5();
    virtual void c6();
    virtual void c7();
    virtual void c8();
    virtual void c9();
    virtual void c10();
    virtual void c11();
    virtual void SaveLinkID(void*);
    char pad[0x250 - 4];
    VOut* out;
    void WriteObjectLink(NiFixedString*);
};
struct NiObjSave
{
    void SaveBinaryX();
};
// @fnv 0x00a5c5b0
// pdb: NiObjectNET::SaveBinary | NiObjectNET.obj | retail, call graph, high
// pdb params: kStream
// pdb locals: uiExtraDataSize, pkController, i, pkExtra, j
void __fastcall SaveNiObjectLinks(char* self, int, VStream* kStream)
{
    reinterpret_cast<NiObject*>(self)->NiObject::LinkObject(*reinterpret_cast<NiStream*>(kStream));
    kStream->WriteObjectLink(reinterpret_cast<NiFixedString*>(self + 8));
    unsigned int uiStreamableExtraCount = 0;
    unsigned short i;
    for (i = 0; i < *reinterpret_cast<unsigned short*>(self + 0x14); i++)
    {
        VExtra* pkExtra = (*reinterpret_cast<VExtra***>(self + 0x10))[i];
        if (pkExtra->IsGeometryController())
            uiStreamableExtraCount++;
    }
    VOut* out = kStream->out;
    out->pos += out->write(out, &uiStreamableExtraCount, 4, 4, 1);
    unsigned short j;
    for (j = 0; j < *reinterpret_cast<unsigned short*>(self + 0x14); j++)
    {
        VExtra* pkExtra = (*reinterpret_cast<VExtra***>(self + 0x10))[j];
        if (pkExtra->IsGeometryController())
            kStream->SaveLinkID(pkExtra);
    }
    VCtrl* pkController = *reinterpret_cast<VCtrl**>(self + 0xc);
    while (pkController && !pkController->IsStreamableC())
        pkController = pkController->next;
    kStream->SaveLinkID(pkController);
}
}  // namespace fnv_00a5c5b0

// PC 0x00a5c290: shared scene CopyMemberData lives in fnv_native_objectnet_stream.inl.

// Deleting destructor of an NiObjectNET-style object: drop extra data, the controller and the name, then free.

extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(long volatile* plAddend);

class C7B0RefObject
{
  public:
    virtual void Unk00();
    virtual void DeleteThis();

    long m_lRefCount;

    void DecRefCount()
    {
        if (::InterlockedDecrement(&m_lRefCount) == 0)
            DeleteThis();
    }
};

template <class T> class C7B0Pointer
{
  public:
    __forceinline ~C7B0Pointer()
    {
        if (m_pObject != 0)
            m_pObject->DecRefCount();
    }

    T* m_pObject;
};

class C7B0Object
{
  public:
    virtual ~C7B0Object() throw();

    int unk04;
};

class C7B0ObjectNET : public C7B0Object
{
  public:
    __forceinline virtual ~C7B0ObjectNET() throw()
    {
        DeleteExtraData();
    }

    static void operator delete(void* pvMem, unsigned int uiSize);

    void DeleteExtraData() throw();
    C7B0ObjectNET* DestroyObject(unsigned int uiFlags);

    NiFixedString m_kName;
    C7B0Pointer<C7B0RefObject> m_spController;
    int unk10;
    int unk14;
};

// Runs the C7B0ObjectNET destructor and, when uiFlags has bit 0 set, frees the object, returning this.
// @fnv 0x00a5c7b0
C7B0ObjectNET* C7B0ObjectNET::DestroyObject(unsigned int uiFlags)
{
    this->C7B0ObjectNET::~C7B0ObjectNET();
    if (uiFlags & 1)
        C7B0ObjectNET::operator delete(this, sizeof(C7B0ObjectNET));
    return this;
}

// PC 0x00a5c820: the typed comparison is shared in NiObjectNETEquality.inl.

// PC 0x00a5c6a0: NiObjectNET::PostLinkObject lives with the native extra-data storage.

struct FUN_00a5bca0_shell : public NiObjectNET
{
    bool SetExtraDataName(NiExtraData*);
};

extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(long volatile*);

extern char* _EmptyFS;
class NiTexture;
struct Holder
{
    bool NiObjectNET_InsertExtraData(NiTexture*);
};
struct RTTIName
{
    const char* m_pcName;
};
struct RTTISource
{
    virtual void V0();
    virtual void V1();
    virtual const RTTIName* GetRTTI() const;
};
int NiSprintf(char*, unsigned int, const char*, ...);
char* FUN_00ec7750(const char*, const char*);
char* CopyFilePath(char*, unsigned int, const char*, unsigned int);
int _strcat_s(char*, unsigned int, const char*);
void NiFree(void*);

// When the extra has no name, derive one from its RTTI and index before insertion.
// @fnv 0x00a5bca0
// pdb: NiObjectNET::AddExtraData | NiObjectNET.obj | retail, string-set bridge, medium
// pdb note: debug build links it to NiExtraDataController::SetExtraDataName
// pdb params: kKey, pkExtra
bool FUN_00a5bca0_shell::SetExtraDataName(NiExtraData* pkExtra)
{
    if (!pkExtra)
        return false;
    if (!pkExtra->m_kName.m_kHandle)
    {
        const char* pcRTTI = ((RTTISource*)pkExtra)->GetRTTI()->m_pcName;
        if (pcRTTI && strlen(pcRTTI))
        {
            char pcSuffix[6];
            NiSprintf(pcSuffix, 6, "ED%03d", *(unsigned short*)((char*)this + 0x14));
            const char* pcSubstr = FUN_00ec7750(pcRTTI, "ExtraData");
            unsigned int uiStrLength = 0;
            if (pcSubstr > pcRTTI)
                uiStrLength = pcSubstr - pcRTTI;
            unsigned int uiLen = uiStrLength + strlen(pcSuffix) + 1;
            char* pcGeneratedKey = (char*)_NiMalloc(uiLen);
            CopyFilePath(pcGeneratedKey, uiLen, pcRTTI, uiStrLength);
            _strcat_s(pcGeneratedKey, uiLen, pcSuffix);
            pkExtra->SetName(::NiFixedString(static_cast<const char*>(pcGeneratedKey)));
            NiFree(pcGeneratedKey);
        }
    }
    return ((Holder*)this)->NiObjectNET_InsertExtraData((NiTexture*)pkExtra);
}

struct FUN_00a5be90_shell : public NiObjectNET
{
    bool DeleteExtraDataByKey(const NiFixedString& kKey);
};

// Search by interned name handle, preserving the Win32 address ordering.
// @fnv 0x00a5be90
// pdb: NiObjectNET::RemoveExtraData | NiObjectNET.obj | retail, call graph, high
// pdb params: kKey
// pdb locals: sBottom, sTop, sMiddle, dtCompare
bool FUN_00a5be90_shell::DeleteExtraDataByKey(const NiFixedString& kKey)
{
    if (m_usExtraDataSize == 0)
        return false;

    EnterCriticalSection(&g_NiObjectNETExtraDataLock);

    if ((const char*)kKey == _EmptyFS)
    {
        LeaveCriticalSection(&g_NiObjectNETExtraDataLock);
        return false;
    }

    short sLow = 0;
    short sHigh = m_usExtraDataSize - 1;
    short sMiddle;
    int dtCompare;

    while (sLow <= sHigh)
    {
        sMiddle = (sLow + sHigh) >> 1;
        dtCompare = static_cast<int>(reinterpret_cast<std::uintptr_t>(kKey.m_kHandle) -
                                     reinterpret_cast<std::uintptr_t>(m_ppkExtra[sMiddle]->m_kName.m_kHandle));
        if (dtCompare == 0)
        {
            ((NiExtraDataDeleteProxy*)this)->DeleteExtraData(sMiddle);
            LeaveCriticalSection(&g_NiObjectNETExtraDataLock);
            return true;
        }
        if (dtCompare > 0)
        {
            sLow = sMiddle + 1;
        }
        else
        {
            sHigh = sMiddle - 1;
        }
    }

    LeaveCriticalSection(&g_NiObjectNETExtraDataLock);
    return false;
}

extern ::MemoryManager g_memoryManager;
struct FUN_00a5c780
{
    void* m_pData;
    virtual ~FUN_00a5c780();
    static void operator delete(void* p)
    {
        g_memoryManager.Deallocate(p);
    }
};
// Frees the m_pData buffer held by the object via NiFree.
// @fnv 0x00a5c780
FUN_00a5c780::~FUN_00a5c780()
{
    NiFree(m_pData);
}

