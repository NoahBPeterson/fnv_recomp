
// src/gamebryo2.2/corelibs/nianimation/nirotdata.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/nirotdata.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiRotData.h"
#include "../../../../include/NiTrackStream.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiRTTI.h"
#include "fnv_animation_keys.h"

static_assert(NiAnimationKey::NUMKEYTYPES == FnvKeys::Modes, "rotation key registry width");

// @fnv 0x00a48150
const NiRTTI* NiRotData::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a48220
void NiRotData::SetKeys(TimedRotationKey* keys, unsigned count, NiAnimationKey::KeyType type)
{
    if (m_pkKeys) {
        using Release = void (__cdecl*)(void*);
        FnvKeys::View<Release>{FnvKeys::Delete, KeyRow}[m_eType](m_pkKeys);
    }

    const bool populated = keys && count;
    m_uiNumKeys = populated ? count : 0;
    m_pkKeys = populated ? keys : nullptr;
    m_eType = populated ? type : NiAnimationKey::NOINTERP;
    m_ucKeySize = populated ? FnvKeys::registry.sizes[KeyRow + type] : 0;
}

void __cdecl ReleaseObjectArray(void*);
extern int DAT_0109844c;
struct MM00a47ba0
{
    void __thiscall _DeallocateAlias(void*);
};
extern MM00a47ba0 g_memoryManager;
struct Struct00a47ba0
{
    int _0;
    void* _4;
    void* FUN_00a47ba0(unsigned int);
};
// @fnv 0x00a47ba0
void* Struct00a47ba0::FUN_00a47ba0(unsigned int auiFlags)
{
    void* p = _4;
    ((void**)this)[0] = (void*)&DAT_0109844c;
    ReleaseObjectArray(p);
    if (auiFlags & 1)
        g_memoryManager._DeallocateAlias(this);
    return this;
}

// @fnv 0x00a481e0
NiRotData::~NiRotData()
{
    if (m_pkKeys) {
        using Release = void (__cdecl*)(void*);
        FnvKeys::View<Release>{FnvKeys::Delete, KeyRow}[m_eType](m_pkKeys);
    }
}

namespace fnv_00a49d00 {
// Reads the rotation key data stored at offset 0x40 of the NiRotData and writes its key, count, key size and key array to the output pointers, or zeros if absent.
// @fnv 0x00a49d00
void __fastcall GetRotKeyData(NiRotData* pThis, int, TimedRotationKey** ppkKeysOut, int* piKeyOut, int* piCountOut,
                              unsigned char* pKeySize)
{
    NiRotData* pkKey = *(NiRotData**)((char*)pThis + 0x40);
    if (pkKey)
    {
        *piKeyOut = pkKey->m_uiNumKeys;
        *piCountOut = pkKey->m_eType;
        *pKeySize = pkKey->m_ucKeySize;
        *ppkKeysOut = pkKey->m_pkKeys;
    }
    else
    {
        *piKeyOut = 0;
        *piCountOut = 0;
        *ppkKeysOut = 0;
        *pKeySize = 0;
    }
}
}  // namespace fnv_00a49d00

struct SelfStub
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void v36();
    virtual void v37();
    virtual void v38();
    virtual void v39();
    virtual void v40();
    virtual void v41();
    virtual void v42();
    virtual void v43();
    virtual void v44();
    virtual void v45();
    virtual void v46();
    virtual void v47();
    virtual void v48();
    virtual void v49();
    virtual void v50();
    virtual void v51();
    virtual void v52(char*);
    void BSShaderLightingProperty_CopyMembers(char*, void*);
    void Lighting30ShaderProperty_CopyMembers(char*, void*);
};
// Calls FUN_00b702b0 with the given arguments, then invokes v52 on the same char pointer.
// @fnv 0x00b665d0
// src: COMMUNITY 0x00b665d0
// pdb: BSShaderPPLightingProperty::CopyMembers | BSShaderPPLightingProperty.obj | retail, call graph, low
// pdb note: debug build links it to Lighting30ShaderProperty::CopyMembers
// pdb params: pDest, arCloneData
void SelfStub::Lighting30ShaderProperty_CopyMembers(char* a, void* b)
{
    BSShaderLightingProperty_CopyMembers(a, b);
    v52(a);
}

struct S00b66600
{
    virtual void v00();
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual void v06();
    virtual void v07();
    virtual void v08();
    virtual void v09();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void v36();
    virtual void v37();
    virtual void v38();
    virtual void v39();
    virtual void v40();
    virtual void v41();
    virtual void v42();
    virtual void v43();
    virtual void v44();
    virtual void v45();
    virtual void v46();
    virtual void v47();
    virtual void v48();
    virtual void v49();
    virtual void v50();
    virtual void v51();
    virtual void v52(int);
};
void __fastcall BSShaderLightingProperty_CopyTo(S00b66600*, int, int);
// Calls FUN_00b70290 with the two int arguments, then invokes the virtual method v52 on the object with the second argument.
// @fnv 0x00b66600
// src: XBOX_PDB 0x00b66600
// pdb: BSShaderPPLightingProperty::CopyTo | BSShaderPPLightingProperty.obj | retail, upstream name already matches, high
// pdb params: pDest
void __fastcall BSShaderPPLightingProperty_CopyTo(S00b66600* p, int aiFirst, int aiSecond)
{
    BSShaderLightingProperty_CopyTo(p, aiFirst, aiSecond);
    p->v52(aiSecond);
}

// @fnv 0x00a48160
bool NiRotData::IsEqual(NiObject* object) const
{
    if (!NiObject::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiRotData*>(object);
    if (m_uiNumKeys != other->m_uiNumKeys || m_eType != other->m_eType || m_ucKeySize != other->m_ucKeySize)
        return false;

    using Equal = bool (__cdecl*)(const void*, const void*);
    auto equal = FnvKeys::View<Equal>{FnvKeys::Equal, KeyRow}[m_eType];
    auto* a = reinterpret_cast<const unsigned char*>(m_pkKeys);
    auto* b = reinterpret_cast<const unsigned char*>(other->m_pkKeys);
    for (unsigned i = 0; i < m_uiNumKeys; ++i)
        if (!equal(a + i * m_ucKeySize, b + i * m_ucKeySize))
            return false;
    return true;
}

// @fnv 0x00a484c0
void NiRotData::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObject::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiNumKeys", m_uiNumKeys));
}

struct FUN_00b66620_cls
{
    int unk00;
    int unk04;
    int unk08;
    int unk0C;
    int unk10;
    int unk14;
    int unk18;
    int unk1C;
    int unk20;
    int unk24;
    int unk28;
    int unk2C;
    int unk30;
    int unk34;
    int unk38;
    int unk3C;
    int unk40;
    int unk44;
    int unk48;
    int unk4C;
    int unk50;
    int unk54;
    int unk58;
    int unk5C;
    int unk60;
    int unk64;
    int unk68;
    int unk6C;
    int unk70;
    int unk74;
    int unk78;
    int unk7C;
    int unk80;
    int unk84;
    int unk88;
    int unk8C;
    int unk90;
    int unk94;
    int unk98;
    int unk9C;
    int unkA0;
    int unkA4;
    int unkA8;
    int unkAC;
    int unkB0;
    int unkB4;
    int unkB8;
    int unkBC;
    int unkC0;
    int unkC4;
    int unkC8;
    int unkCC;
    int unkD0;
    int unkD4;
    int m_d8;
    void BSShaderPPLightingProperty_SetClampD3D(int value);
};

// Stores 3 when the incoming value differs from 3, otherwise 0.
// @fnv 0x00b66620
// src: XBOX_PDB 0x00b66620
void FUN_00b66620_cls::BSShaderPPLightingProperty_SetClampD3D(int value)
{
    m_d8 = (value != 3) ? 3 : 0;
}

// @fnv 0x00a48380
void NiRotData::LoadBinary(NiStream& stream)
{
    NiObject::LoadBinary(stream);
    unsigned count = 0;
    NiTrackStream::Read(stream, count);
    if (!count)
        return; // Empty records do not replace an existing track.

    auto type = NiAnimationKey::NOINTERP;
    NiTrackStream::Read(stream, type);
    m_ucKeySize = FnvKeys::registry.sizes[KeyRow + type];
    using Create = void* (__cdecl*)(NiStream&, unsigned);
    using Fill = void (__cdecl*)(void*, unsigned, unsigned char);
    auto* keys = FnvKeys::View<Create>{FnvKeys::Create, KeyRow}[type](stream, count);
    FnvKeys::View<Fill>{FnvKeys::Fill, KeyRow}[type](keys, count, m_ucKeySize);
    SetKeys(static_cast<TimedRotationKey*>(keys), count, type);
}

// @fnv 0x00a48440
void NiRotData::SaveBinary(NiStream& stream)
{
    NiObject::SaveBinary(stream);
    NiTrackStream::Write(stream, m_uiNumKeys);
    if (m_uiNumKeys) {
        NiTrackStream::Write(stream, m_eType);
        using Save = void (__cdecl*)(NiStream&, void*, unsigned);
        FnvKeys::View<Save>{FnvKeys::Save, KeyRow}[m_eType](stream, m_pkKeys, m_uiNumKeys);
    }
}

extern int(__stdcall* DAT_00fdf1c0)(void*);
extern int(__stdcall* DAT_00fdf1c4)(void*);

// Obtains an object, fills its keys using the current key data and time arguments, then assigns it to ppRival with reference counting.
// @fnv 0x00a48280
void __fastcall CopyRotData(NiRotData* self, int, float fTime, float fDuration, NiRotData** ppRival)
{
    NiRotData* pNew = 0;

    self->ResolveObjectPointer(reinterpret_cast<NiPointer<NiObject>&>(pNew));

    NiRotData* pCopy = pNew;
    if (pCopy != 0)
        DAT_00fdf1c0(&pCopy->m_uiRefCount);

    if (self->m_uiNumKeys > 0)
    {
        void* pKeys = nullptr;
        unsigned int uiNumKeys = 0;
        NiAnimationKey::CopySequence(NiAnimationKey::ROTKEY, self->m_eType, self->m_pkKeys, self->m_uiNumKeys, fTime, fDuration, pKeys, uiNumKeys);
        pCopy->SetKeys(static_cast<TimedRotationKey*>(pKeys), uiNumKeys, self->m_eType);
    }

    NiRotData* pOld = *ppRival;
    int(__stdcall * releaseRef)(void*) = DAT_00fdf1c4;

    if (pOld != pCopy)
    {
        if (pOld != 0)
        {
            if (releaseRef(&pOld->m_uiRefCount) == 0)
                pOld->DeleteThis();
        }

        *ppRival = pCopy;

        if (pCopy != 0)
            DAT_00fdf1c0(&pCopy->m_uiRefCount);
    }

    if (pCopy != 0)
    {
        if (releaseRef(&pCopy->m_uiRefCount) == 0)
            pCopy->DeleteThis();
    }

    NiRotData* pDestroy = pNew;
    if (pDestroy != 0)
    {
        if (releaseRef(&pDestroy->m_uiRefCount) == 0)
            pDestroy->DeleteThis();
    }
}
