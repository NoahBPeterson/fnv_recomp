#include "../../../../include/BSFadeNode.h"
#include "../../../../include/NiBoolInterpController.h"
#include "../../../../include/NiBoolData.h"
#include "NiBoolTrack.h"
#include "../../../../include/NiBoolInterpolator.h"
#include "../../../../include/NiBoolTimelineInterpolator.h"
#include "../../../../include/NiKeyBasedInterpolator.h"
#include "../../../../include/StrArr.h"

// src/gamebryo2.2/corelibs/nianimation/nibooltimelineinterpolator.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/nibooltimelineinterpolator.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

extern "C" void* NiBoolTimelineInterpolator_ms_RTTI; // src: XBOX_RETAIL_PDB 0x011f4044 (old: g_011f4044)

// @fnv 0x00a52d70
// src: COMMUNITY 0x00a52d70
void* __cdecl NiBoolTimelineInterpolator_GetRTTI()
{
    return &NiBoolTimelineInterpolator_ms_RTTI;
}

#include "NiBoolDataPointer.inl"

// @fnv 0x00a52fe0
NiObject* __cdecl NiBoolTimelineInterpolator::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiBoolTimelineInterpolator));
    return storage ? new (storage) NiBoolTimelineInterpolator(nullptr) : nullptr;
}

inline NiBoolTimelineInterpolator::NiBoolTimelineInterpolator() throw() : NiBoolInterpolator(nullptr)
{
    m_uiPreviousIdx = 0;
    m_bPreviousValue = false;
}


void __cdecl UpdateState_00a3ca30();
void __cdecl _delete(void*, unsigned int);
extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(long volatile*);
// Decrements the reference count of m_ptr and calls DeleteThis when it reaches zero, then calls FUN_00a3ca30 and frees this if flag bit 0 is set.
// @fnv 0x00a52f30
// pdb: NiBoolTimelineInterpolator::`scalar deleting destructor' | NiBoolTimelineInterpolator.obj | retail, object-file run extension, low
void* NiBoolTimelineInterpolator::ReleaseRef(unsigned int auiFlags)
{
    NiBoolData* p = m_spBoolData.m_pObject;
    if (p)
    {
        if (InterlockedDecrement(reinterpret_cast<volatile long*>(&p->m_uiRefCount)) == 0)
            p->DeleteThis();
    }
    typedef void (__thiscall* DestroyBase)(NiBoolInterpolator*);
    reinterpret_cast<DestroyBase>(&UpdateState_00a3ca30)(this);
    if (auiFlags & 1)
        _delete(this, 0x20);
    return this;
}

void __cdecl FUN_00a536d0();
char* __cdecl _FUN_00a7d330(const char*);
// Appends the string returned by _FUN_00a7d330(g_011f4044) to pkStrings, growing it via SetSize when full, after calling FUN_00a536d0.
// @fnv 0x00a53020
void NiBoolTimelineInterpolator::AppendString(StrArr* pkStrings)
{
    typedef void (__thiscall* AppendBaseStrings)(NiBoolInterpolator*, StrArr*);
    reinterpret_cast<AppendBaseStrings>(&FUN_00a536d0)(this, pkStrings);
    char* pszStr = _FUN_00a7d330((const char*)NiBoolTimelineInterpolator_ms_RTTI);
    unsigned int uiSize = pkStrings->m_usSize;
    if (uiSize >= pkStrings->m_usMaxSize)
        pkStrings->SetSize(uiSize + pkStrings->m_usGrowBy);
    pkStrings->SetAt(uiSize, pszStr);
}

// @fnv 0x00a53500
// src: XBOX_RETAIL_PDB 0x00a53500
// pdb: NiBoolInterpolator::CreateObject | NiBoolInterpolator.obj | retail, object-file gap fill, high
// pdb locals: pkObject
NiObject* __cdecl NiBoolInterpolator::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiBoolInterpolator));
    return storage ? new (storage) NiBoolInterpolator : nullptr;
}

// Timeline adds only the previous key index and previous boolean.
// @fnv 0x00a52f00
// pdb: NiBoolTimelineInterpolator::NiBoolTimelineInterpolator | NiBoolTimelineInterpolator.obj | retail, upstream name already matches, high
// pdb params: pkBoolData
NiBoolTimelineInterpolator::NiBoolTimelineInterpolator(NiBoolData* pkBoolData)
    : NiBoolInterpolator(pkBoolData)
{
    m_uiPreviousIdx = 0;
    m_bPreviousValue = 0;
}

// Evaluates the boolean key timeline at time, updating index, cached and m_bBoolValue, and returns whether a value is available via out.
// @fnv 0x00a52d80
// pdb: NiBoolTimelineInterpolator::Update | NiBoolTimelineInterpolator.obj | retail, object-file run extension, low
// pdb params: fTime, pkInterpTarget, bValue
// pdb locals: uiNumKeys, pkKeys, ucSize, eType, bInterpValue, bBoolValue, uiCurrentIdx, bValueToFind, ui
bool NiBoolTimelineInterpolator::UpdateBool(float time, NiObjectNET*, bool& out)
{
    unsigned char& cached = m_bBoolValue;
    if (m_fLastTime == time)
    {
        if (cached == NiInterpolator::INVALID_BOOL)
        {
            out = false;
            return false;
        }
        out = cached != 0;
        return true;
    }
    const auto* data = m_spBoolData.m_pObject;
    if (data && data->m_uiNumKeys) {
        const auto* keys = reinterpret_cast<const unsigned char*>(data->m_pkKeys);
        const unsigned count = data->m_uiNumKeys;
        const unsigned char stride = data->m_ucKeySize;
        m_uiPreviousIdx = m_uiLastIdx;
        const unsigned char sample = NiTrackSampling::SampleBool(time, keys, data->m_eType, count,
                                                                 &m_uiLastIdx, stride);
        unsigned char result = sample;
        if (sample == m_bPreviousValue) {
            // A timeline must expose a skipped transition, including across wrap.
            // Neither cached endpoint participates in the search.
            const unsigned char opposite = !sample;
            const auto skipped = [&](unsigned first, unsigned end) {
                for (unsigned i = first; i < end; ++i)
                    if (keys[i * stride + 4] == opposite)
                        return true;
                return false;
            };
            if (m_uiPreviousIdx > m_uiLastIdx) {
                if (skipped(m_uiPreviousIdx + 1, count) || skipped(0, m_uiLastIdx))
                    result = opposite;
            } else if (skipped(m_uiPreviousIdx + 1, m_uiLastIdx)) {
                result = opposite;
            }
        }
        cached = result != 0;
        m_bPreviousValue = sample;
    }
    if (cached == NiInterpolator::INVALID_BOOL)
    {
        out = false;
        return false;
    }
    out = cached != 0;
    m_fLastTime = time;
    return true;
}


// @fnv 0x00a53480
// src: XBOX_RETAIL_PDB 0x00a53480
// pdb: NiBoolInterpolator::CopyMembers | NiBoolInterpolator.obj | retail, object-file gap fill, high
// pdb params: pkDest, kCloning
void NiBoolInterpolator::CopyMembers(NiBoolInterpolator* pkDest, CloningProcess& kCloning)
{
    NiObject::CopyMemberData(pkDest, kCloning);
    pkDest->m_bBoolValue = m_bBoolValue;
    pkDest->m_spBoolData = m_spBoolData;
    pkDest->m_uiLastIdx = m_uiLastIdx;
}

// The four PC timeline slots are jumps to the boolean payload handlers.
// @fnv 0x00a514d0
void NiBoolTimelineInterpolator::LinkObject(NiStream& stream)
{
    NiBoolInterpolator::LinkObject(stream);
}

// @fnv 0x00a52d00
void NiBoolTimelineInterpolator::SaveBinary(NiStream& stream)
{
    NiBoolInterpolator::SaveBinary(stream);
}

// @fnv 0x00a52ce0
void NiBoolTimelineInterpolator::LoadBinary(NiStream& stream)
{
    NiBoolInterpolator::LoadBinary(stream);
}

// @fnv 0x00a52cf0
bool NiBoolTimelineInterpolator::RegisterStreamables(NiStream& stream)
{
    return NiBoolInterpolator::RegisterStreamables(stream);
}

bool __cdecl FUN_00a53220();
// @fnv 0x00a52d10
// src: XBOX_PDB 0x00a52d10
bool NiBoolTimelineInterpolator::IsEqual_00a52d10()
{
    typedef bool (__thiscall* IsEqualBase)(NiBoolInterpolator*);
    return reinterpret_cast<IsEqualBase>(&FUN_00a53220)(this);
}

// Allocates a timeline interpolator and copies its base state into the clone.
// @fnv 0x00a52f80
// src: XBOX_PDB 0x00a52f80
// pdb: NiBoolTimelineInterpolator::CreateClone | NiBoolTimelineInterpolator.obj | retail, object-file run extension, low
// pdb params: kCloning
// pdb locals: pkObject
NiBoolTimelineInterpolator* NiBoolTimelineInterpolator::CreateClone_00a52f80(CloningProcess& cloning)
{
    NiBoolTimelineInterpolator* p = new NiBoolTimelineInterpolator;
    NiBoolInterpolator::CopyMembers(p, cloning);
    return p;
}
