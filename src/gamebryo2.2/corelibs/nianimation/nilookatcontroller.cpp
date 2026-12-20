#include "../../../../include/BSFaceGenMorphData.h"
#include "../../../../include/NiObject.h"
#include "../../../../include/NiAVObject.h"
#include "../../../../include/NiLookAtController.h"
#include "../../../../include/NiTrackStream.h"
#include "../../../../include/NiStream.h"
#include <cstddef>

#if defined(_M_IX86)
static_assert(sizeof(NiLookAtController) == 0x3c &&
              offsetof(NiLookAtController, m_uFlags) == 0x34 &&
              offsetof(NiLookAtController, m_pkLookAt) == 0x38, "NiLookAtController Win32 layout");
#endif
#include "../../../../include/StrArr.h"
#include "../../../../include/NiTPointerMap.h"
#include "../../../../include/NiPoint3.h"
#include "../../../../include/NiPoint3Unitize.h"

// src/gamebryo2.2/corelibs/nianimation/nilookatcontroller.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/nilookatcontroller.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

extern "C" void* NiLookAtController_ms_RTTI; // src: XBOX_RETAIL_PDB 0x011f3f98 (old: CtrlRTTI_B_a42b70/g_011f3f98)

// @fnv 0x00a4cd30
// src: COMMUNITY 0x00a4cd30
void* __cdecl NiLookAtController_GetRTTI()
{
    return &NiLookAtController_ms_RTTI;
}

void __cdecl FUN_00a6d290();
extern "C" __declspec(noinline) void __cdecl _delete(void* p, unsigned int flags);

// Calls FUN_00a6d290, then frees this with _delete when flags has bit 0 set, and returns this.
// @fnv 0x00a4cd40
void* __thiscall NiLookAtController::FUN_00a4cd40(unsigned int flags)
{
    FUN_00a6d290();
    if (flags & 1)
        _delete(this, 0x3c);
    return this;
}

struct BaseStub
{
    void FUN_00a6d830(StrArr*);
};
char* _FUN_00a7d330(const char*);

// Appends the string returned by _FUN_00a7d330(g_011f3f98) to pkStrings, growing its size first if it is full.
// @fnv 0x00a4cef0
void NiLookAtController::AppendString(StrArr* pkStrings)
{
    ((BaseStub*)this)->FUN_00a6d830(pkStrings);
    char* s = _FUN_00a7d330((const char*)NiLookAtController_ms_RTTI);
    unsigned int sz = pkStrings->m_usSize;
    if (sz >= pkStrings->m_usMaxSize)
    {
        unsigned int gr = pkStrings->m_usGrowBy;
        pkStrings->SetSize(gr + sz);
    }
    pkStrings->SetAt(sz, s);
}

// @fnv 0x00a4c840
void NiLookAtController::LinkObject(NiStream& stream)
{
    NiTimeController::LinkObject(stream);
    // Look-at is a borrowed scene reference, unlike the animation tracks.
    m_pkLookAt = static_cast<NiAVObject*>(stream.GetLoadedObject());
}

// @fnv 0x00a4c860
bool NiLookAtController::RegisterStreamables(NiStream& stream)
{
    if (!NiTimeController::RegisterStreamables(stream))
        return false;
    if (m_pkLookAt)
        m_pkLookAt->RegisterStreamables(stream);
    return true;
}

// @fnv 0x00a4ce20
void NiLookAtController::LoadBinary(NiStream& stream)
{
    NiTimeController::LoadBinary(stream);
    if (stream.m_uiNifFileVersion < 0x0A000102)
        m_uFlags = (stream.m_usNiTimeControllerFlags >> 5) & 0xff;
    else
        NiTrackStream::Read(stream, m_uFlags);
    stream.ReadLinkID();
}

struct BaseClone
{
    void FUN_00a6d0c0(void* item);
};

// Resolves the look-at object through the cloning map after the base controller.
// @fnv 0x00a4ccd0
// pdb: NiLookAtController::CreateClone | NiLookAtController.obj | retail, object-file run extension, low
// pdb params: kCloning
// pdb locals: pkObject
void NiLookAtController::LookupAndLinkItem(void* apItem)
{
    NiObject* local;
    void* pItem;
    bool bFound;
    NiAVObject* pResolved;
    // NiTimeController uses this object cloning map; its GetAt is bound to 0x00a53c30.
    NiTPointerMap<NiObject*, NiObject*>* pMap;

    pItem = apItem;
    reinterpret_cast<BaseClone*>(this)->FUN_00a6d0c0(pItem);
    pMap = *reinterpret_cast<NiTPointerMap<NiObject*, NiObject*>**>(pItem);
    apItem = 0;
    pMap->GetAt(this, reinterpret_cast<NiObject*&>(apItem));
    if (m_pkLookAt != 0)
    {
        bFound = (*reinterpret_cast<NiTPointerMap<NiObject*, NiObject*>**>(pItem))->GetAt(m_pkLookAt, local);
        if (!bFound)
        {
            pResolved = m_pkLookAt;
        }
        else
        {
            pResolved = static_cast<NiAVObject*>(local);
        }
        static_cast<NiLookAtController*>(apItem)->m_pkLookAt = pResolved;
    }
}

// @fnv 0x00a4cea0
void NiLookAtController::SaveBinary(NiStream& stream)
{
    NiTimeController::SaveBinary(stream);
    NiTrackStream::Write(stream, m_uFlags);
    stream.SaveLinkID(m_pkLookAt);
}

struct BaseCopy
{
    void FUN_00a6cfe0(NiTimeController* destination, void* process);
};
extern int DAT_01098c14;
void __fastcall FUN_00a6d220(void*) throw();

// The base constructor's nonthrowing entry is not declared in the shared header.
inline NiLookAtController* AllocateLookAtController()
{
    NiLookAtController* controller = static_cast<NiLookAtController*>(
        BSFaceGenMorphData::operator new(sizeof(NiLookAtController)));
    NiLookAtController* result;
    if (controller)
    {
        FUN_00a6d220(controller);
        *reinterpret_cast<void**>(controller) = &DAT_01098c14;
        controller->m_pkLookAt = 0;
        controller->m_uFlags = 0;
        controller->m_uiObjectFlags &= ~0x40;
        result = controller;
    }
    else
        result = 0;
    return result;
}

// @fnv 0x00a4cd60
// src: XBOX_PDB 0x00a4cd60
NiLookAtController* NiLookAtController::CreateClone_00a4cd60(void* pkCloning)
{
    NiLookAtController* pkClone = AllocateLookAtController();
    reinterpret_cast<BaseCopy*>(this)->FUN_00a6cfe0(pkClone, pkCloning);
    pkClone->m_uFlags = m_uFlags;
    pkClone->m_pkLookAt = m_pkLookAt;
    return pkClone;
}

// @fnv 0x00a4cde0
void* __cdecl CreateMorphData()
{
    return AllocateLookAtController();
}

// PC compares the optional target, not the look-at axis or flip bits.
// @fnv 0x00a4c890
bool NiLookAtController::IsEqual(NiObject* object) const
{
    if (!NiTimeController::IsEqual(object))
        return false;
    auto* rhs = static_cast<NiLookAtController*>(object)->m_pkLookAt;
    if (!m_pkLookAt || !rhs)
        return m_pkLookAt == rhs;
    return m_pkLookAt->IsEqual(rhs);
}

struct S00a4c8e0_Pt
{
    float x, y, z;
    S00a4c8e0_Pt()
    {}
    S00a4c8e0_Pt(float a, float b, float c) : x(a), y(b), z(c)
    {}
    S00a4c8e0_Pt operator-(const S00a4c8e0_Pt& b) const
    {
        return S00a4c8e0_Pt(x - b.x, y - b.y, z - b.z);
    }
    S00a4c8e0_Pt operator+(const S00a4c8e0_Pt& b) const
    {
        return S00a4c8e0_Pt(x + b.x, y + b.y, z + b.z);
    }
    S00a4c8e0_Pt operator*(float f) const
    {
        return S00a4c8e0_Pt(x * f, y * f, z * f);
    }
    S00a4c8e0_Pt operator-() const
    {
        return S00a4c8e0_Pt(-x, -y, -z);
    }
    S00a4c8e0_Pt& operator-=(const S00a4c8e0_Pt& p)
    {
        x -= p.x;
        y -= p.y;
        z -= p.z;
        return *this;
    }
    float Dot(const S00a4c8e0_Pt& p) const
    {
        return x * p.x + y * p.y + z * p.z;
    }
    S00a4c8e0_Pt Cross(const S00a4c8e0_Pt& p) const
    {
        return S00a4c8e0_Pt(y * p.z - z * p.y, z * p.x - x * p.z, x * p.y - y * p.x);
    }
};
struct S00a4c8e0_Mat
{
    float m00, m01, m02, m10, m11, m12, m20, m21, m22;
    S00a4c8e0_Pt FUN_004b4500(const S00a4c8e0_Pt&) const;
    S00a4c8e0_Mat FUN_00a588a0(const S00a4c8e0_Mat&) const;
    void Identity()
    {
        m00 = 1;
        m01 = 0;
        m02 = 0;
        m10 = 0;
        m11 = 1;
        m12 = 0;
        m20 = 0;
        m21 = 0;
        m22 = 1;
    }
    void Column0(const S00a4c8e0_Pt& p)
    {
        m00 = p.x;
        m10 = p.y;
        m20 = p.z;
    }
    void Column1(const S00a4c8e0_Pt& p)
    {
        m01 = p.x;
        m11 = p.y;
        m21 = p.z;
    }
    void Column2(const S00a4c8e0_Pt& p)
    {
        m02 = p.x;
        m12 = p.y;
        m22 = p.z;
    }
};

extern S00a4c8e0_Mat DAT_011a9448;

inline bool NiLookAtController::GetFlip() const
{
    return (m_uFlags & 1) != 0;
}
inline unsigned short NiLookAtController::GetAxis() const
{
    return (m_uFlags & 6) >> 1;
}
inline bool NiLookAtController::IsActive() const
{
    return ((m_uiObjectFlags >> 3) & 1) != 0;
}

// Rotates the controlled node to face the target node by building a look-at matrix from their world positions and applying the parent transform.
// @fnv 0x00a4c8e0
// pdb: NiLookAtController::Update | NiLookAtController.obj | retail, upstream name already matches, high
// pdb params: UpdateData
// pdb locals: kParentWorldRot, kTargetWorldPos, pkParent, kMyWorldPos, pkTarget, kRot, kAt, kRight, kUp, fDot
void NiLookAtController::Update(NiUpdateData& UpdateData)
{
    if (!m_pkLookAt || !IsActive())
        return;
    S00a4c8e0_Pt targetPos = reinterpret_cast<const S00a4c8e0_Pt&>(m_pkLookAt->m_kWorld.m_Translate);
    NiAVObject* node = reinterpret_cast<NiAVObject*>(m_pkTarget);
    NiAVObject* pParent = reinterpret_cast<NiAVObject*>(node->m_pkParent);
    S00a4c8e0_Mat parentRot;
    S00a4c8e0_Pt worldPos;
    if (pParent)
    {
        parentRot = reinterpret_cast<const S00a4c8e0_Mat&>(pParent->m_kWorld.m_Rotate);
        float parentScale = pParent->m_kWorld.m_fScale;
        worldPos = reinterpret_cast<const S00a4c8e0_Pt&>(pParent->m_kWorld.m_Translate) + parentRot.FUN_004b4500(reinterpret_cast<const S00a4c8e0_Pt&>(node->m_kLocal.m_Translate)) * parentScale;
    }
    else
    {
        parentRot = DAT_011a9448;
        worldPos = reinterpret_cast<const S00a4c8e0_Pt&>(node->m_kLocal.m_Translate);
    }
    S00a4c8e0_Pt at = targetPos - worldPos;
    S00a4c8e0_Mat rot;
    float fDistSq = at.Dot(at);
    if (fDistSq < 0.001f)
    {
        rot.Identity();
    }
    else
    {
        FnvMath::UnitizeComponents(at.x, at.y, at.z);
        S00a4c8e0_Pt up;
        float d;
        if (at.z < 1.001f && at.z > 0.9990000128746033)
        {
            up = {NiPoint3::UNIT_Y.x, NiPoint3::UNIT_Y.y, NiPoint3::UNIT_Y.z};
            d = at.y;
        }
        else
        {
            up = {NiPoint3::UNIT_Z.x, NiPoint3::UNIT_Z.y, NiPoint3::UNIT_Z.z};
            d = at.z;
        }
        up -= at * d;
        FnvMath::UnitizeComponents(up.x, up.y, up.z);
        if (!GetFlip())
            at = -at;
        S00a4c8e0_Pt right = up.Cross(at);
        switch (GetAxis())
        {
        case 0:
            rot.Column0(at);
            rot.Column1(up);
            rot.Column2(-right);
            break;
        case 1:
            rot.Column0(right);
            rot.Column1(at);
            rot.Column2(-up);
            break;
        case 2:
            rot.Column0(right);
            rot.Column1(up);
            rot.Column2(at);
            break;
        }
        rot = parentRot.FUN_00a588a0(rot);
    }
    reinterpret_cast<S00a4c8e0_Mat&>(node->m_kLocal.m_Rotate) = rot;
}
