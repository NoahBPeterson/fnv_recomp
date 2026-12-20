#include "../../../../include/NiFloatKey.h"
#include "fnv_animation_keys.h"
#include "../../../../include/NiMathTolerance.h"
#include "../../../../include/NiPoint3.h"
#include "../../../../include/NiPoint3Unitize.h"
#include "../../../../include/NiPathInterpolator.h"
#include "../../../../include/NiKeyBasedInterpolator.h"
#include "../../../../include/NiFloatData.h"
#include "../../../../include/NiObject.h"
#include "../../../../include/NiPosData.h"
#include "../../../../include/NiRefObject.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiQuaternion.h"
#include "../../../../include/NiMatrix3.h"
#include "../../../../include/NiPointer.h"
#include "../../../../include/NiQuatTransform.h"
#include "../../../../include/NiTrackStream.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiCloningProcess.h"
#include <cfloat>
#include <cstring>
#include <new>

// src/gamebryo2.2/corelibs/nianimation/nipathinterpolator.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/nipathinterpolator.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

extern "C" void* g_011f3f68;

// @fnv 0x00a3dab0
// src: COMMUNITY 0x00a3dab0
void* __cdecl NiPosData_GetRTTI()
{
    return &g_011f3f68;
}

// The path and its percent-along-path curve are independent channels.
unsigned short NiPathInterpolator::GetKeyChannelCount() const
{
    return 2;
}

// @fnv 0x00a3da80
NiAnimationKey::KeyContent NiPathInterpolator::GetKeyContent(unsigned short usChannel) const
{
    if (usChannel == 0)
        return NiAnimationKey::POSKEY;
    return usChannel == 1 ? NiAnimationKey::FLOATKEY : NiAnimationKey::NUMKEYCONTENTS;
}

// @fnv 0x00a3dae0
// src: GAMEBRYO_LIB 0x00a3dae0
// pdb: NiPathInterpolator::GetKeyCount | NiPathInterpolator.obj | debug, upstream name already matches, high
// pdb params: usChannel
unsigned int NiPathInterpolator::GetColorKeyCount(unsigned short usChannel) const
{
    if (usChannel == 0 && m_spPathData)
        return m_spPathData->m_uiNumKeys;
    if (usChannel == 1 && m_spPctData)
        return m_spPctData->m_uiNumKeys;
    return 0;
}

// @fnv 0x00a3db10
NiAnimationKey::KeyType NiPathInterpolator::GetKeyType(unsigned short usChannel) const
{
    if (usChannel == 0 && m_spPathData)
        return m_spPathData->m_eType;
    if (usChannel == 1 && m_spPctData)
        return m_spPctData->m_eType;
    return NiAnimationKey::NOINTERP;
}

// @fnv 0x00a3db40
// src: GAMEBRYO_LIB 0x00a3db40
// pdb: NiPathInterpolator::GetKeyArray | NiPathInterpolator.obj | debug, upstream name already matches, high
// pdb params: usChannel
// pdb locals: uiNumKeys, pkKeys, ucSize, eType
NiAnimationKey* NiPathInterpolator::GetChannelKeys(unsigned short usChannel) const
{
    if (usChannel == 0 && m_spPathData)
        return reinterpret_cast<NiAnimationKey*>(m_spPathData->m_pkKeys);
    if (usChannel == 1 && m_spPctData)
        return reinterpret_cast<NiAnimationKey*>(m_spPctData->m_pkKeys);
    return nullptr;
}

// @fnv 0x00a3db70
// src: GAMEBRYO_LIB 0x00a3db70
// pdb: NiPathInterpolator::GetKeyStride | NiPathInterpolator.obj | debug, upstream name already matches, high
// pdb params: usChannel
// pdb locals: uiNumKeys, ucSize, eType
unsigned char NiPathInterpolator::GetColorKeySize(unsigned short usChannel) const
{
    if (usChannel == 0 && m_spPathData)
        return m_spPathData->m_ucKeySize;
    if (usChannel == 1 && m_spPctData)
        return m_spPctData->m_ucKeySize;
    return 0;
}

bool NiPathInterpolator::GetChannelPosed(unsigned short) const
{
    return false;
}

// @fnv 0x00a3dde0
const NiRTTI* NiPathInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

bool NiPathInterpolator::IsTransformValueSupported() const
{
    return true;
}

// @fnv 0x00a3dc50
void NiPathInterpolator::SetActiveTimeRange(float start, float end)
{
    if (m_spPctData)
        m_spPctData->GuaranteeKeysAtStartAndEnd(start, end);
}

extern "C" void __cdecl FUN_00a48fb0();
extern "C" void __cdecl _delete(void*, unsigned int);

struct FUN_00a3dac0_shell
{
    void* __thiscall DestroyIfOdd(short idx);
};

// Calls FUN_00a48fb0, then deletes this with size 24 when idx has bit 0 set, and returns this.
// @fnv 0x00a3dac0
void* __thiscall FUN_00a3dac0_shell::DestroyIfOdd(short idx)
{
    FUN_00a48fb0();
    if (idx & 1)
        _delete(this, 24);
    return this;
}

// @fnv 0x00a3ddf0
// src: GAMEBRYO_LIB 0x00a3ddf0
// pdb: NiPathInterpolator::GenPathInterp | NiPathInterpolator.obj | retail, upstream name already matches, high
// pdb params: iI1, iI2, fNormTime
// pdb locals: kResult, uiNumPathKeys, pkPathKeys, pfnInterp, ePathType, ucSize
NiPoint3 NiPathInterpolator::GenPathInterp(unsigned first, unsigned second, float time)
{
    const auto* data = m_spPathData;
    const auto type = data ? data->m_eType : NiAnimationKey::NOINTERP;
    const auto stride = data ? data->m_ucKeySize : 0;
    const auto* keys = data ? reinterpret_cast<const unsigned char*>(data->m_pkKeys) : nullptr;
    using Sample = void (__cdecl*)(float, const NiAnimationKey*, const NiAnimationKey*, void*);
    const FnvKeys::View<Sample> sample{FnvKeys::Interpolate, NiAnimationKey::POSKEY * FnvKeys::Modes};
    NiPoint3 result;
    sample[type](time, keys ? reinterpret_cast<const NiAnimationKey*>(keys + first * stride) : nullptr,
        keys ? reinterpret_cast<const NiAnimationKey*>(keys + second * stride) : nullptr, &result);
    return result;
}

// @fnv 0x00a3e980 is the compiler-generated scalar deleting destructor.
// pdb: NiPathInterpolator::`scalar deleting destructor' | NiPathInterpolator.obj | retail, object-file gap fill, high

// @fnv 0x00a3f4d0
void NiPathInterpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiKeyBasedInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(NiPathInterpolator::GetRTTI()->m_pcName));
}

// @fnv 0x00a3dc80
void NiPathInterpolator::ProcessClone(CloningProcess& cloning)
{
    NiObject::ProcessClone(cloning);
    if (m_spPathData)
        m_spPathData->ProcessClone(cloning);
    if (m_spPctData)
        m_spPctData->ProcessClone(cloning);
}

// @fnv 0x00a3dcc0
bool NiPathInterpolator::RegisterStreamables(NiStream& stream)
{
    if (!NiKeyBasedInterpolator::RegisterStreamables(stream))
        return false;
    if (m_spPathData)
        m_spPathData->RegisterStreamables(stream);
    if (m_spPctData)
        m_spPctData->RegisterStreamables(stream);
    return true;
}


// @fnv 0x00a3f4b0
NiObject* __cdecl NiPathInterpolator::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiPathInterpolator));
    return storage ? new (storage) NiPathInterpolator(nullptr, nullptr) : nullptr;
}

// @fnv 0x00a3dba0
void NiPathInterpolator::GetInterpolatorTimeRange(float& begin, float& end) const
{
    // Only the percent-along-path track controls playback time on PC.
    constexpr unsigned short percent = 1;
    begin = FLT_MAX;
    end = -FLT_MAX;
    if (GetColorKeyCount(percent))
    {
        const auto* first = GetKeyAt(0, percent);
        const auto* last = GetKeyAt(GetColorKeyCount(percent) - 1, percent);
        if (first && last)
        {
            if (first->m_fTime < begin)
                begin = first->m_fTime;
            if (last->m_fTime > end)
                end = last->m_fTime;
        }
    }
    if (begin == FLT_MAX && end == -FLT_MAX)
        begin = end = 0.f;
}

// @fnv 0x00a3ed90
void NiPathInterpolator::LoadBinary(NiStream& stream)
{
    NiKeyBasedInterpolator::LoadBinary(stream);
    NiTrackStream::Read(stream, m_uFlags);
    NiTrackStream::Read(stream, m_eBankDir);
    NiTrackStream::Read(stream, m_fMaxBankAngle);
    NiTrackStream::Read(stream, m_fSmoothing);
    NiTrackStream::Read(stream, m_sFollowAxis);
    // Path and percent are deferred links; LinkObject consumes them in order.
    stream.ReadLinkID();
    stream.ReadLinkID();
}

// @fnv 0x00a3ef70
void NiPathInterpolator::SaveBinary(NiStream& stream)
{
    NiKeyBasedInterpolator::SaveBinary(stream);
    NiTrackStream::Write(stream, m_uFlags);
    NiTrackStream::Write(stream, m_eBankDir);
    NiTrackStream::Write(stream, m_fMaxBankAngle);
    NiTrackStream::Write(stream, m_fSmoothing);
    NiTrackStream::Write(stream, m_sFollowAxis);
    stream.SaveLinkID(m_spPathData);
    stream.SaveLinkID(m_spPctData);
}

__declspec(dllimport) long __stdcall InterlockedIncrement(long* p);
__declspec(dllimport) long __stdcall InterlockedDecrement(long* p);
void* __cdecl NiMalloc(unsigned int);

__forceinline void NiRefObject::IncRefCount()
{
    InterlockedIncrement((long*)&m_uiRefCount);
}
__forceinline void NiRefObject::DecRefCount()
{
    if (InterlockedDecrement((long*)&m_uiRefCount) == 0)
        DeleteThis();
}

template <class T> static __forceinline void IncrementPathPointer(T* value) throw()
{
    if (value)
        value->IncRefCount();
}
template <class T> static void AssignPathPointer(T*& slot, T* value)
{
    if (slot == value)
        return;
    if (slot)
        slot->DecRefCount();
    slot = value;
    if (slot)
        slot->IncRefCount();
}
inline void NiPathInterpolator::SetBit(bool value, unsigned short mask)
{
    if (value) m_uFlags |= mask;
    else m_uFlags &= ~mask;
}
inline bool NiPathInterpolator::GetBit(unsigned short mask) const { return (m_uFlags & mask) != 0; }
inline unsigned short NiPathInterpolator::GetField(unsigned short mask, unsigned short pos) const { return (m_uFlags & mask) >> pos; }
inline bool NiPathInterpolator::GetConstVelocity() const { return (GetField(0x10, 4) & 1) != 0; }
inline bool NiPathInterpolator::GetCVDataNeedsUpdate() const { return GetBit(1); }
inline void NiPathInterpolator::SetCVDataNeedsUpdate(bool value) { SetBit(value, 1); }
inline bool NiPathInterpolator::TimeHasChanged(float time) const { return m_fLastTime != time; }
inline void NiPathInterpolator::SetConstVelocity(bool b)
{
    SetBit(b, 0x10);
    if (b && GetBit(1)) { m_fTotalLength = CalcTotalLength(); SetBit(false, 1); }
}
inline PositionKeyInterpolator* NiPathInterpolator::GetPathKeys(unsigned int& count, unsigned int& type, unsigned char& stride) const
{
    NiPosData* data = m_spPathData;
    if (data) { count = data->m_uiNumKeys; type = data->m_eType; stride = data->m_ucKeySize; return (PositionKeyInterpolator*)data->m_pkKeys; }
    count = 0; type = 0; stride = 0; return 0;
}

// @fnv 0x00a3f2f0
// src: XBOX_PDB 0x00a3f2f0
// pdb: NiPathInterpolator::CopyMembers | NiPathInterpolator.obj | retail, object-file run extension, low
// pdb params: pkDest, kCloning
// pdb locals: uiNumPathKeys, ePathType, ucSize, uiDestSize
void NiPathInterpolator::CopyMembers(NiPathInterpolator* pDest, CloningProcess& kCloning)
{
    NiObject::CopyMemberData(pDest, kCloning);
    pDest->m_uFlags = m_uFlags;
    if (m_spPathData)
        AssignPathPointer(pDest->m_spPathData, static_cast<NiPosData*>(m_spPathData->MakeClone(kCloning)));
    if (m_spPctData)
        AssignPathPointer(pDest->m_spPctData, static_cast<NiFloatData*>(m_spPctData->MakeClone(kCloning)));
    pDest->SetBit(GetBit(4), 4);
    pDest->SetBit(GetBit(8), 8);
    pDest->m_eBankDir = m_eBankDir;
    pDest->SetConstVelocity(GetBit(0x10));
    pDest->SetBit(GetBit(0x20), 0x20);
    pDest->m_fMaxBankAngle = m_fMaxBankAngle;
    pDest->m_fSmoothing = m_fSmoothing;
    pDest->m_sFollowAxis = m_sFollowAxis;
    pDest->SetBit(GetBit(0x40), 0x40);
    pDest->SetBit(GetBit(2), 2);
    if (m_pfPartialLength)
    {
        unsigned int uiNumKeys = m_spPathData ? m_spPathData->m_uiNumKeys : 0;
        unsigned int uiSize = uiNumKeys * sizeof(float);
        pDest->m_pfPartialLength = (float*)NiMalloc(uiSize);
        memcpy(pDest->m_pfPartialLength, m_pfPartialLength, uiSize);
    }
    pDest->m_fTotalLength = m_fTotalLength;
}

// @fnv 0x00a3f520
NiObject* NiPathInterpolator::MakeClone(CloningProcess& kCloning)
{
    void* memory = NiObject::operator new(sizeof(NiPathInterpolator));
    NiPathInterpolator* pkClone = memory ? ::new (memory) NiPathInterpolator(0, 0) : 0;
    CopyMembers(pkClone, kCloning);
    return pkClone;
}

struct MyPosKey
{
    float m_fTime;
};

static __forceinline MyPosKey* GetKey(MyPosKey* pkKeys, unsigned int uiIndex, unsigned char ucKeySize)
{
    return (MyPosKey*)((const char*)pkKeys + uiIndex * ucKeySize);
}

// @fnv 0x00a3ec30
// pdb: NiPathInterpolator::GetLoc | NiPathInterpolator.obj | retail, object-file run extension, low
// pdb params: fTime, uiI1, uiI2, fNormTime
// pdb locals: uiNumPathKeys, pkPathKeys, bFound, bFirstLoop, ui2, ePathType, ucSize, ui1
void NiPathInterpolator::FindKeyPair(float fTime, unsigned int& ruiKey0, unsigned int& ruiKey1, float& rfNormTime)
{
    if (GetBit(0x10))
    {
        GetPercentLoc(fTime, ruiKey0, ruiKey1, rfNormTime);
        unk10 = ruiKey0;
        return;
    }

    NiPosData* pkPathData = (NiPosData*)m_spPathData;
    unsigned int uiNumKeys;
    unsigned char ucKeySize;
    MyPosKey* pkKeys = 0;
    if (pkPathData)
    {
        uiNumKeys = pkPathData->m_uiNumKeys;
        ucKeySize = pkPathData->m_ucKeySize;
        pkKeys = (MyPosKey*)pkPathData->m_pkKeys;
    }
    else
    {
        uiNumKeys = 0;
        ucKeySize = 0;
    }

    if (fTime <= pkKeys->m_fTime)
    {
        ruiKey0 = 0;
        ruiKey1 = 1;
        rfNormTime = 0.0f;
        return;
    }

    MyPosKey* pkLastKey = GetKey(pkKeys, uiNumKeys - 1, ucKeySize);
    if (fTime >= pkLastKey->m_fTime)
    {
        ruiKey0 = uiNumKeys - 2;
        ruiKey1 = uiNumKeys - 1;
        rfNormTime = 1.0f;
        return;
    }

    unsigned int uiKey = unk10;
    unsigned int uiNextKey = 0;
    bool m_bIsBest = true;
    while (uiKey < uiNumKeys - 1)
    {
        if (fTime == GetKey(pkKeys, uiKey, ucKeySize)->m_fTime)
        {
            unk10 = uiKey;
            uiNextKey = uiKey + 1;
            break;
        }

        MyPosKey* pkKey = GetKey(pkKeys, uiKey, ucKeySize);
        if (pkKey->m_fTime < fTime && GetKey(pkKeys, uiKey + 1, ucKeySize)->m_fTime > fTime)
        {
            unk10 = uiKey;
            uiNextKey = uiKey + 1;
            break;
        }

        if (uiKey == uiNumKeys - 2 && m_bIsBest)
        {
            uiKey = 0;
            m_bIsBest = false;
        }
        else
        {
            uiKey++;
        }
    }

    MyPosKey* pkKey0 = GetKey(pkKeys, uiKey, ucKeySize);
    MyPosKey* pkKey1 = GetKey(pkKeys, uiNextKey, ucKeySize);
    rfNormTime = (fTime - pkKey0->m_fTime) / (pkKey1->m_fTime - pkKey0->m_fTime);
    ruiKey0 = uiKey;
    ruiKey1 = uiNextKey;
}

static const float kNegMax = -3.402823466e+38f;

// @fnv 0x00a3f060
// pdb: NiPathInterpolator::NiPathInterpolator | NiPathInterpolator.obj | retail, upstream name already matches, high
// pdb params: pkPathData, pkPctData
__declspec(noinline) NiPathInterpolator::NiPathInterpolator(NiPosData* pkPathData, NiFloatData* pkPctData)
    : m_spPathData(pkPathData),
      m_spPctData((IncrementPathPointer(m_spPathData), pkPctData)),
      m_kRotation((IncrementPathPointer(m_spPctData), NiInterpolator::INVALID_QUATERNION)),
      m_kPosition()
{
    m_kPosition = NiInterpolator::INVALID_POINT3;
    m_fMaxBankAngle = 0.0f;
    m_fSmoothing = 0.0f;
    m_fPathLength = 0.0f;
    m_fTotalLength = -1.0f;
    m_fLast = kNegMax;
    m_uiPathKeyCount = 0;
    m_uiPercentKeyCount = 0;
    m_eBankDir = 1;
    m_sFollowAxis = 0;
    m_pfPartialLength = 0;
    m_uFlags = 3;
}

#include <math.h>

// Normalizes fTime to [0,1], locates the path key segment containing the target distance, and refines the local parameter via Newton iteration.
// @fnv 0x00a3ea60
// src: GAMEBRYO_LIB 0x00a3ea60
// pdb: NiPathInterpolator::GetPercentLoc | NiPathInterpolator.obj | retail, upstream name already matches, high
// pdb params: fPercent, uiI1, uiI2, fNormTime
// pdb locals: uiNumPathKeys, iMaxIterations, fDist, fTime, ui0, ePathType, ucSize, fLength, ui1, i, fDiff, fTolerance
void NiPathInterpolator::GetPercentLoc(float fPercent, unsigned int& uiI1, unsigned int& uiI2, float& fNormTime)
{
    unsigned int uiNumKeys = m_spPathData ? m_spPathData->m_uiNumKeys : 0;
    if (fPercent == 0.0f)
    {
        uiI1 = 0;
        uiI2 = 1;
        fNormTime = 0.0f;
        return;
    }
    if (fPercent < 0.0f)
        fPercent = (float)fmod(fPercent, 1.0f) + 1.0f;
    if (fPercent == 1.0f)
    {
        uiI1 = uiNumKeys - 2;
        uiI2 = uiNumKeys - 1;
        fNormTime = 1.0f;
        return;
    }
    if (fPercent > 1.0f)
        fPercent = (float)fmod(fPercent, 1.0f);

    float fTargetDistance = fPercent * m_fTotalLength;
    float fAccumulatedDistance = 0.0f;
    float fLocalTime = 0.0f;
    unsigned int i1 = 0, i2 = 1;
    for (; i1 < uiNumKeys - 1; i1++, i2++)
    {
        if (fTargetDistance <= m_pfPartialLength[i2])
        {
            fAccumulatedDistance = fTargetDistance - m_pfPartialLength[i1];
            fLocalTime = fAccumulatedDistance / (m_pfPartialLength[i2] - m_pfPartialLength[i1]);
            break;
        }
    }
    for (int it = 0; it < 32; it++)
    {
        float fError = PathLength(i1, i2, fLocalTime) - fAccumulatedDistance;
        if (fabs(fError) <= 0.0001f)
            break;
        fLocalTime = (float)(fLocalTime - fError / PathSpeed(i1, i2, fLocalTime));
    }
    uiI1 = i1;
    uiI2 = i2;
    fNormTime = fLocalTime;
}

// @fnv 0x00a3ee80
void NiPathInterpolator::LinkObject(NiStream& stream)
{
    NiKeyBasedInterpolator::LinkObject(stream);
    AssignPathPointer(m_spPathData, static_cast<NiPosData*>(stream.GetLoadedObject()));
    AssignPathPointer(m_spPctData, static_cast<NiFloatData*>(stream.GetLoadedObject()));
    SetCVDataNeedsUpdate(true);
    if (GetConstVelocity())
        SetConstantVelocityData();
    if (m_spPathData && m_spPathData->m_uiNumKeys)
    {
        using Curvature = float (__cdecl*)(PositionKeyInterpolator*, unsigned);
        const FnvKeys::View<Curvature> curve{FnvKeys::Curvature, NiAnimationKey::POSKEY * FnvKeys::Modes};
        m_fPathLength = curve[m_spPathData->m_eType](m_spPathData->m_pkKeys, m_spPathData->m_uiNumKeys);
    }
}

static const float kInvalidValue = -3.4028234663852886e+38F;
inline bool PointEquals(const NiPoint3& a, const NiPoint3& b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

inline void NiQuatTransform::GetTransformScale(void* kTranslate)
{
    *reinterpret_cast<NiPoint3*>(&m_kTranslate) = *static_cast<const NiPoint3*>(kTranslate);
}

__forceinline void NiQuatTransform::SetLocalRotation(void* value)
{
    memcpy(&m_kRotate, value, sizeof(NiQuaternion));
}

inline void NiQuatTransform::MakeInvalid()
{
    m_fScale = qy = m_kTranslate = kInvalidValue;
}

// Computes the path position and optional rotation at fTime, writes them into kValue, and returns whether the transform was updated.
// @fnv 0x00a3f120
// pdb: NiPathInterpolator::Update | NiPathInterpolator.obj | retail, object-file run extension, low
// pdb params: fTime, pkInterpTarget, kValue
// pdb locals: fNormTime, uiNumPathKeys, pkPathKeys, uiNumPctKeys, ui2, pkPctKeys, fPct, ePctType, ePathType, ucPctSize, ucPathSize, ui1, kRefFrame
bool NiPathInterpolator::UpdateTransform(float fTime, NiObjectNET*, NiQuatTransform& kValue)
{
    if (!TimeHasChanged(fTime))
    {
        if (PointEquals(m_kPosition, NiInterpolator::INVALID_POINT3))
        {
            kValue.MakeInvalid();
            return false;
        }
        kValue.GetTransformScale(&m_kPosition);
        if (GetFollow())
            kValue.SetLocalRotation(&m_kRotation);
        return true;
    }

    if (!m_spPctData || !m_spPctData->m_pkKeys || !m_spPathData || !m_spPathData->m_pkKeys)
        return false;
    float fPct = NiFloatKey::InterpolatePosition(fTime, m_spPctData->m_pkKeys,
        m_spPctData->m_eType, m_spPctData->m_uiNumKeys, m_uiPercentKeyCount, m_spPctData->m_ucKeySize);

    unsigned iI1, iI2;
    FindKeyPair(fPct, iI1, iI2, fPct);

    if (GetFollow())
    {
        NiMatrix3 kRot;
        CalcRefFrame(iI1, iI2, fPct, &kRot);
        m_kRotation.FromRotationMatrix(kRot);
    }

    m_kPosition = GenPathInterp(iI1, iI2, fPct);

    kValue.GetTransformScale(&m_kPosition);
    if (GetFollow())
        kValue.SetLocalRotation(&m_kRotation);

    m_fZValue = fTime;
    return true;
}

// @fnv 0x00a3e7b0
bool NiPathInterpolator::IsEqual(NiObject* other) const
{
    if (!NiObject::IsEqual(other))
        return false;
    const auto* path = static_cast<NiPathInterpolator*>(other);
    if ((m_spPathData != nullptr) != (path->m_spPathData != nullptr) ||
        (m_spPathData && !m_spPathData->IsEqual(path->m_spPathData)))
        return false;
    if ((m_spPctData != nullptr) != (path->m_spPctData != nullptr) ||
        (m_spPctData && !m_spPctData->IsEqual(path->m_spPctData)))
        return false;

    if ((m_pfPartialLength != nullptr) != (path->m_pfPartialLength != nullptr))
        return false;
    if (m_pfPartialLength)
    {
        const unsigned count = m_spPathData ? m_spPathData->m_uiNumKeys : 0;
        if (std::memcmp(m_pfPartialLength, path->m_pfPartialLength, count * sizeof(float)))
            return false;
    }
    return m_fTotalLength == path->m_fTotalLength && (m_uFlags & 0x7f) == (path->m_uFlags & 0x7f) &&
           m_eBankDir == path->m_eBankDir && m_fMaxBankAngle == path->m_fMaxBankAngle &&
           m_fSmoothing == path->m_fSmoothing && m_sFollowAxis == path->m_sFollowAxis;
}

inline void NiMatrix3::SetCol(unsigned int column, const NiPoint3& point)
{
    (&m_pEntry[0][0])[column] = point.x;
    (&m_pEntry[1][0])[column] = point.y;
    (&m_pEntry[2][0])[column] = point.z;
}

inline void NiMatrix3::GetCol(unsigned int uiCol, NiPoint3& col) const
{
    col.x = (&m_pEntry[0][0])[uiCol];
    col.y = (&m_pEntry[1][0])[uiCol];
    col.z = (&m_pEntry[2][0])[uiCol];
}

#include <math.h>
namespace fnv_00a3de50 {
struct FV3
{
    float x, y, z;
    FV3()
    {}
    FV3(float a, float b, float c) : x(a), y(b), z(c)
    {}
    FV3 operator-() const
    {
        FV3 v;
        v.x = -x;
        v.y = -y;
        v.z = -z;
        return v;
    }
    FV3 __thiscall FUN_004b3800(const FV3&) const;
    FV3 __thiscall FUN_00439e90(const FV3&) const;
};
struct PathBlend
{
    FV3* __thiscall FUN_00439e90(FV3*, const FV3*);
};
extern char DAT_011a9448;
extern float DAT_011f3e40;
extern unsigned int DAT_011f3e44;
extern float DAT_01097304;
extern unsigned int g_pathBankFactorInitialized;
extern float g_pathBankFactor;
extern "C" double __cdecl atan(double);
extern void __cdecl ComputeFrenetFrame(float, MyPosKey*, MyPosKey*, unsigned int, FV3*, FV3*, FV3*, float*);
extern FV3 __cdecl FUN_004a3760(float, const FV3&);


// Computes the path basis matrix at a given time by interpolating position, tangent, and curvature, applying m_fLastPercent, axis, and bank adjustments.
// @fnv 0x00a3de50
}  // namespace fnv_00a3de50
using namespace fnv_00a3de50;

// src: XBOX_RETAIL_PDB 0x00a3de50
// pdb: NiPathInterpolator::CalcRefFrame | NiPathInterpolator.obj | retail, object-file run extension, high
// pdb params: ui1, ui2, fNormTime, kRefFrame
// pdb locals: uiNumPathKeys, pkPathKeys, kTmp2, kTm, kNormal, ePathType, kBinormal, ucSize, kTmp, fCurvature, kTangent, fA1, kNormal1, fA0, kTmpTan, fCurvature1, ui2a, ui1a, right, up, kTemp, kBankMat, fBankAmt
void __thiscall NiPathInterpolator::CalcRefFrame(unsigned int ui1, unsigned int ui2, float fNormTime, NiMatrix3* kRefFrame)
{
    NiMatrix3* out = kRefFrame;
    NiMatrix3 transform;
    ::memcpy(&transform, &DAT_011a9448, 36);
    unsigned int count, type;
    unsigned char stride;
    MyPosKey* pKeys = (MyPosKey*)GetPathKeys(count, type, stride);
    if (count < 2)
    {
        *out = transform;
        return;
    }
    {
        FV3 vPosition, vTangent, normal;
        float curvature, otherCurvature;
        if (GetBit(4))
        {
            ComputeFrenetFrame(fNormTime, GetKey(pKeys, ui1, stride), GetKey(pKeys, ui2, stride), type,
                               &vPosition, &vTangent, &normal, &curvature);
            if (m_fSmoothing != 0.0f)
            {
                float firstWeight, secondWeight;
                unsigned int index;
                if (fNormTime >= 1.0f - m_fSmoothing)
                {
                    if (!GetBit(2) && ui2 == count - 1)
                        index = 0;
                    else
                        index = ui2;
                    if (index < count - 1)
                    {
                        FV3 vOtherPos, vOtherTangent;
                        firstWeight = (m_fSmoothing + (1.0f - fNormTime)) / (2.0f * m_fSmoothing);
                        secondWeight = 1.0f - firstWeight;
                        ComputeFrenetFrame(1.0f - m_fSmoothing, GetKey(pKeys, ui1, stride),
                                           GetKey(pKeys, ui2, stride), type, &vOtherPos, &vTangent, &normal,
                                           &curvature);
                        ComputeFrenetFrame(m_fSmoothing, GetKey(pKeys, index, stride), GetKey(pKeys, index + 1, stride),
                                           type, &vOtherPos, &vOtherTangent, &normal, &otherCurvature);
                        vTangent =
                            FUN_004a3760(firstWeight, vTangent).FUN_00439e90(FUN_004a3760(secondWeight, vOtherTangent));
                        FnvMath::UnitizeComponents(vTangent.x, vTangent.y, vTangent.z);
                        curvature = firstWeight * curvature + secondWeight * otherCurvature;
                        normal = vPosition.FUN_004b3800(vTangent);
                    }
                }
                else if (fNormTime <= m_fSmoothing)
                {
                    if (!GetBit(2) && ui1 == 0)
                        index = count - 1;
                    else
                        index = ui1;
                    if (index >= 1)
                    {
                        FV3 vOtherPos, vOtherTangent;
                        secondWeight = (m_fSmoothing - fNormTime) / (2.0f * m_fSmoothing);
                        firstWeight = 1.0f - secondWeight;
                        ComputeFrenetFrame(m_fSmoothing, GetKey(pKeys, ui1, stride),
                                           GetKey(pKeys, ui2, stride), type, &vOtherPos, &vTangent, &normal,
                                           &curvature);
                        ComputeFrenetFrame(1.0f - m_fSmoothing, GetKey(pKeys, index - 1, stride),
                                           GetKey(pKeys, index, stride), type, &vOtherPos, &vOtherTangent, &normal,
                                           &otherCurvature);
                        vTangent =
                            FUN_004a3760(firstWeight, vTangent).FUN_00439e90(FUN_004a3760(secondWeight, vOtherTangent));
                        FnvMath::UnitizeComponents(vTangent.x, vTangent.y, vTangent.z);
                        curvature = firstWeight * curvature + secondWeight * otherCurvature;
                        normal = vPosition.FUN_004b3800(vTangent);
                    }
                }
            }
            transform.SetCol(0, (const NiPoint3&)vPosition);
            transform.SetCol(1, (const NiPoint3&)-vTangent);
            transform.SetCol(2, (const NiPoint3&)-normal);
        }
        else
        {
            ComputeFrenetFrame(fNormTime, GetKey(pKeys, ui1, stride), GetKey(pKeys, ui2, stride), type,
                               &vPosition, &vTangent, &normal, &curvature);
            transform.SetCol(0, (const NiPoint3&)vPosition);
            const NiPoint3 vBasis = NiPoint3::UNIT_Z.CrossProduct(NiPoint3(vPosition.x, vPosition.y, vPosition.z));
            transform.SetCol(1, vBasis);
            FV3 vBinormal;
            float fCrossPosY = vPosition.y;
            float fCrossPosX = vPosition.x;
            float fCrossBasisX = vBasis.x;
            vBinormal.x = fCrossPosY * vBasis.z - vPosition.z * vBasis.y;
            vBinormal.y = fCrossBasisX * vPosition.z - fCrossPosX * vBasis.z;
            vBinormal.z = vBasis.y * fCrossPosX - fCrossBasisX * fCrossPosY;
            transform.SetCol(2, (const NiPoint3&)vBinormal);
        }
        if (GetBit(64))
        {
            FV3 vCol;
            static_cast<const NiMatrix3&>(transform).GetCol(0, (NiPoint3&)vCol);
            transform.SetCol(0, (const NiPoint3&)-vCol);
            static_cast<const NiMatrix3&>(transform).GetCol(1, (NiPoint3&)vCol);
            transform.SetCol(1, (const NiPoint3&)-vCol);
        }
        FV3 vOld;
        switch (m_sFollowAxis)
        {
        case 1: {
            FV3 vCol;
            static_cast<const NiMatrix3&>(transform).GetCol(0, (NiPoint3&)vOld);
            static_cast<const NiMatrix3&>(transform).GetCol(1, (NiPoint3&)vCol);
            transform.SetCol(0, (const NiPoint3&)-vCol);
            transform.SetCol(1, (const NiPoint3&)vOld);
            break;
        }
        case 2: {
            FV3 vCol;
            static_cast<const NiMatrix3&>(transform).GetCol(0, (NiPoint3&)vOld);
            static_cast<const NiMatrix3&>(transform).GetCol(2, (NiPoint3&)vCol);
            transform.SetCol(0, (const NiPoint3&)-vCol);
            transform.SetCol(2, (const NiPoint3&)vOld);
            break;
        }
        }
        if (GetBit(8))
        {
            if (!(g_pathBankFactorInitialized & 1))
            {
                g_pathBankFactorInitialized |= 1;
                g_pathBankFactor = DAT_01097304;
            }
            otherCurvature = float(m_eBankDir) * m_fMaxBankAngle;
            if (curvature < m_fPathLength)
            {
                float ratio = curvature / m_fPathLength;
                otherCurvature *= g_pathBankFactor * float(atan(ratio));
            }
            NiMatrix3 rotation;
            rotation.MakeRotation(otherCurvature, vPosition.x, vPosition.y, vPosition.z);
            transform = static_cast<const NiMatrix3&>(rotation).operator*(transform);
        }
    }
    *out = transform;
}
