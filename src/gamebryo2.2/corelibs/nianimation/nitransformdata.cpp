#define FNV64_NIPOINTER_INLINE_BODIES
#include "../../../../include/NiTransformData.h"
#undef FNV64_NIPOINTER_INLINE_BODIES
#include "NiRefObject_inline.h"
#include "../../../../include/NiTrackStream.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiFloatsExtraDataController.h"
#include "../../../../include/NiFloatsExtraDataPoint3Controller.h"
#include "../../../../include/NiBlendPoint3Interpolator.h"
#include "fnv_animation_keys.h"
#include "nitransformdata_accepted_decls.h"


// @fnv 0x00a4e2e0
// src: XBOX_DEBUG_PDB 0x00a4e2e0
// pdb: NiTransformData::ReplaceRotAnim | NiTransformData.obj | debug, call graph, high
// pdb params: pkKeys, uiNumKeys, eType
void NiTransformData::ReplaceRotAnim(TimedRotationKey* pkKeys, unsigned int uiNumKeys, NiAnimationKey::KeyType eType)
{
    TimedRotationKey* oldKeys = m_pkRotationKeys;
    if (oldKeys)
    {
        if (m_eRotationKeyType == NiAnimationKey::EULERKEY)
            reinterpret_cast<FnvKeys::EulerKey*>(oldKeys)->ClearFloatKeys();
        using Release = void (__cdecl*)(void*);
        FnvKeys::View<Release>{FnvKeys::Delete, RotRow}[m_eRotationKeyType](oldKeys);
    }
    if (pkKeys && uiNumKeys)
    {
        m_usNumRotKeys = (unsigned short)uiNumKeys;
        m_pkRotationKeys = pkKeys;
        m_eRotationKeyType = eType;
        m_ucRotSize = FnvKeys::registry.sizes[RotRow + eType];
    }
    else
    {
        m_usNumRotKeys = 0;
        m_pkRotationKeys = 0;
        m_eRotationKeyType = NiAnimationKey::NOINTERP;
        m_ucRotSize = 0;
    }
}

// @fnv 0x00a4e350
// src: XBOX_RETAIL_PDB 0x00a4e350
// pdb: NiTransformData::ReplacePosAnim | NiTransformData.obj | retail, call graph, high
// pdb params: pkKeys, uiNumKeys, eType
// pdb locals: pfnDeleteFunc
void NiTransformData::ReplacePosAnim(PositionKeyInterpolator* pkKeys, unsigned int uiNumKeys, NiAnimationKey::KeyType eType)
{
    if (m_pkPositionKeys) {
        using Release = void (__cdecl*)(void*);
        FnvKeys::View<Release>{FnvKeys::Delete, PosRow}[m_ePosType](m_pkPositionKeys);
    }
    SetPositionKeyStorage(pkKeys, uiNumKeys, eType);
}

// Releases the previous scale keys and stores the new key array, count and interpolation type, or clears them when keys or count is zero.
// @fnv 0x00a4e3b0
// src: XBOX_RETAIL_PDB 0x00a4e3b0
// pdb: NiTransformData::ReplaceScaleAnim | NiTransformData.obj | retail, call graph, high
// pdb params: pkKeys, uiNumKeys, eType
// pdb locals: pfnDeleteFunc
void NiTransformData::ReplaceScaleAnim(TimedAnimationKey* pkKeys, unsigned int uiNumKeys, NiAnimationKey::KeyType eType)
{
    if (m_pkScaleKeyArray) {
        using Release = void (__cdecl*)(void*);
        FnvKeys::View<Release>{FnvKeys::Delete, ScaleRow}[m_eScaleType](m_pkScaleKeyArray);
    }
    SetScaleKeyStorage(pkKeys, uiNumKeys, eType);
}

// @fnv 0x00a4ead0
bool NiFloatsExtraDataPoint3Controller::ControlsTransform(NiInterpolator* interpolator, unsigned short index) const
{
    return interpolator->IsPoint3ValueSupported();
}

// Returns true if the base controller and the floats extra data index both match the given object's.
// @fnv 0x00a4eb10
// pdb: NiFloatsExtraDataController::IsEqual | NiFloatsExtraDataController.obj | retail, upstream name already matches, high
// pdb params: pkObject
// pdb locals: pkDest
bool NiFloatsExtraDataController::IsEqual(NiObject* pkObject) const
{
    if (!NiExtraDataController::IsEqual(pkObject))
        return false;
    if (m_iFloatsExtraDataIndex != static_cast<NiFloatsExtraDataController*>(pkObject)->m_iFloatsExtraDataIndex)
        return false;
    return true;
}

// @fnv 0x00a4eb40
const NiRTTI* NiFloatsExtraDataPoint3Controller::GetRTTI() const
{
    return &ms_kRTTI;
}

// @fnv 0x00a4e270 (deleting destructor 00a4e5b0)
NiTransformData::~NiTransformData()
{
    ReplaceRotAnim(nullptr, 0, NiAnimationKey::NOINTERP);
    ReplacePosAnim(nullptr, 0, NiAnimationKey::NOINTERP);
    ReplaceScaleAnim(nullptr, 0, NiAnimationKey::NOINTERP);
}

// @fnv 0x00a4e0a0
const NiRTTI* NiTransformData::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a4eaa0
NiBlendInterpolator* NiFloatsExtraDataPoint3Controller::GetBlendInterpolator(
    unsigned short, bool managerControlled, bool, float threshold, unsigned char size)
{
    return new NiBlendPoint3Interpolator(managerControlled, threshold, size);
}

// @fnv 0x00a4e040
NiObject* __cdecl NiTransformData::CreateObject()
{
    return new NiTransformData;
}

// @fnv 0x00a29ad0
void FnvKeys::EulerKey::ClearFloatKeys()
{
    constexpr FnvKeys::View<void (__cdecl*)(void*)> release{FnvKeys::Delete, 0};
    for (unsigned i = 0; i < 3; ++i) {
        if (keys[i])
            release[types[i]](keys[i]);
        keys[i] = nullptr;
        counts[i] = types[i] = 0;
    }
}

// Stores a1, a2 and a3 into fields at offsets 0x24, 0xa and 0x14, plus a byte from a3, or clears them when a1 or a2 is null.
// @fnv 0x00a4e0b0
void NiTransformData::SetPositionKeyStorage(PositionKeyInterpolator* keys, unsigned int count,
                                                    NiAnimationKey::KeyType type)
{
    if (keys && count)
    {
        m_usNumPosKeys = static_cast<unsigned short>(count);
        m_pkPositionKeys = keys;
        m_ePosType = type;
        m_ucPosSize = FnvKeys::registry.sizes[PosRow + type];
    }
    else
    {
        m_usNumPosKeys = 0;
        m_pkPositionKeys = 0;
        m_ePosType = NiAnimationKey::NOINTERP;
        m_ucPosSize = 0;
    }
}

// @fnv 0x00a4e0f0
void NiTransformData::SetScaleKeyStorage(TimedAnimationKey* keys, unsigned int count,
                                                 NiAnimationKey::KeyType type)
{
    if (keys && count)
    {
        m_usNumScaleKeys = static_cast<unsigned short>(count);
        m_pkScaleKeyArray = keys;
        m_eScaleType = type;
        m_ucScaleSize = FnvKeys::registry.sizes[ScaleRow + type];
    }
    else
    {
        m_usNumScaleKeys = 0;
        m_pkScaleKeyArray = 0;
        m_ucScaleSize = 0;
        m_eScaleType = NiAnimationKey::NOINTERP;
    }
}

// @fnv 0x00a4e990
void NiTransformData::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObject::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d490("m_usNumRotKeys", m_usNumRotKeys));
    AppendViewerString(*strings, NiGetViewerString_00a7d490("m_usNumPosKeys", m_usNumPosKeys));
    AppendViewerString(*strings, NiGetViewerString_00a7d490("m_usNumScaleKeys", m_usNumScaleKeys));
}

// @fnv 0x00a4df40
void NiTransformData::GuaranteeKeysAtStartAndEnd(float start, float end)
{
    unsigned int count;
    void* keys;
    if (m_usNumRotKeys)
    {
        count = m_usNumRotKeys;
        keys = m_pkRotationKeys;
        NiAnimationKey::GuaranteeKeyAtStartAndEnd(NiAnimationKey::ROTKEY, m_eRotationKeyType, keys, count, start, end);
        m_usNumRotKeys = static_cast<unsigned short>(count);
        m_pkRotationKeys = static_cast<TimedRotationKey*>(keys);
    }
    if (m_usNumPosKeys)
    {
        count = m_usNumPosKeys;
        keys = m_pkPositionKeys;
        NiAnimationKey::GuaranteeKeyAtStartAndEnd(NiAnimationKey::POSKEY, m_ePosType, keys, count, start, end);
        m_usNumPosKeys = static_cast<unsigned short>(count);
        m_pkPositionKeys = static_cast<PositionKeyInterpolator*>(keys);
    }
    if (m_usNumScaleKeys)
    {
        count = m_usNumScaleKeys;
        keys = m_pkScaleKeyArray;
        NiAnimationKey::GuaranteeKeyAtStartAndEnd(NiAnimationKey::FLOATKEY, m_eScaleType, keys, count, start, end);
        m_usNumScaleKeys = static_cast<unsigned short>(count);
        m_pkScaleKeyArray = static_cast<TimedAnimationKey*>(keys);
    }
}

// @fnv 0x00a4e130
bool NiTransformData::IsEqual(NiObject* object) const
{
    if (!NiObject::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiTransformData*>(object);
    if (m_usNumRotKeys != other->m_usNumRotKeys || m_eRotationKeyType != other->m_eRotationKeyType ||
        m_usNumPosKeys != other->m_usNumPosKeys || m_ePosType != other->m_ePosType ||
        m_usNumScaleKeys != other->m_usNumScaleKeys || m_eScaleType != other->m_eScaleType ||
        m_ucRotSize != other->m_ucRotSize || m_ucPosSize != other->m_ucPosSize || m_ucScaleSize != other->m_ucScaleSize)
        return false;

    auto same = [](unsigned row, NiAnimationKey::KeyType type, unsigned count, unsigned stride,
                   const void* lhs, const void* rhs) {
        using Equal = bool (__cdecl*)(const void*, const void*);
        auto equal = FnvKeys::View<Equal>{FnvKeys::Equal, row}[type];
        auto* a = static_cast<const unsigned char*>(lhs);
        auto* b = static_cast<const unsigned char*>(rhs);
        for (unsigned i = 0; i < count; ++i)
            if (!equal(a + i * stride, b + i * stride))
                return false;
        return true;
    };
    return same(RotRow, m_eRotationKeyType, m_usNumRotKeys, m_ucRotSize, m_pkRotationKeys, other->m_pkRotationKeys) &&
           same(PosRow, m_ePosType, m_usNumPosKeys, m_ucPosSize, m_pkPositionKeys, other->m_pkPositionKeys) &&
           same(ScaleRow, m_eScaleType, m_usNumScaleKeys, m_ucScaleSize, m_pkScaleKeyArray, other->m_pkScaleKeyArray);
}

// @fnv 0x00a4e410
// src: XBOX_RETAIL_PDB 0x00a4e410
// pdb: NiTransformData::GetSequenceData | NiTransformData.obj | retail, object-file gap fill, high
// pdb params: fStartTime, fEndTime, aspTransformData
// pdb locals: spDeepCopy, pkNewKeys, uiNewNumKeys, spNewData
void NiTransformData::GetSequenceData(float fStartTime, float fEndTime, NiPointer<NiTransformData>& aspTransformData)
{
    NiPointer<NiObject> deepCopy;
    NiObject::ResolveObjectPointer(deepCopy);
    NiPointer<NiTransformData> pkResult(static_cast<NiTransformData*>(deepCopy.m_pObject));
    void* keys = nullptr;
    unsigned count = 0;
    if (m_usNumRotKeys > 0)
    {
        NiAnimationKey::CopySequence(NiAnimationKey::ROTKEY, m_eRotationKeyType, m_pkRotationKeys, m_usNumRotKeys, fStartTime, fEndTime, keys, count);
        pkResult->ReplaceRotAnim(static_cast<TimedRotationKey*>(keys), count, m_eRotationKeyType);
    }
    if (m_usNumPosKeys > 0)
    {
        NiAnimationKey::CopySequence(NiAnimationKey::POSKEY, m_ePosType, m_pkPositionKeys, m_usNumPosKeys, fStartTime, fEndTime, keys, count);
        pkResult->ReplacePosAnim(static_cast<PositionKeyInterpolator*>(keys), count, m_ePosType);
    }
    if (m_usNumScaleKeys > 0)
    {
        NiAnimationKey::CopySequence(NiAnimationKey::FLOATKEY, m_eScaleType, m_pkScaleKeyArray, m_usNumScaleKeys, fStartTime, fEndTime, keys, count);
        pkResult->ReplaceScaleAnim(static_cast<TimedAnimationKey*>(keys), count, m_eScaleType);
    }
    aspTransformData = pkResult;
}

// @fnv 0x00a4e810
// PC 00a4e810: three DWORD counts; each nonempty row adds its type and keys.
void NiTransformData::SaveBinary(NiStream& stream)
{
    NiObject::SaveBinary(stream);
    auto write = [&](NiAnimationKey::KeyContent channel, NiAnimationKey::KeyType type, void* keys, unsigned count) {
        NiTrackStream::Write(stream, count);
        if (!count)
            return;
        NiTrackStream::Write(stream, type);
        using Save = void (__cdecl*)(NiStream&, void*, unsigned);
        const unsigned row = channel * FnvKeys::Modes;
        FnvKeys::View<Save>{FnvKeys::Save, row}[type](stream, keys, count);
    };
    write(NiAnimationKey::ROTKEY, m_eRotationKeyType, m_pkRotationKeys, m_usNumRotKeys);
    write(NiAnimationKey::POSKEY, m_ePosType, m_pkPositionKeys, m_usNumPosKeys);
    write(NiAnimationKey::FLOATKEY, m_eScaleType, m_pkScaleKeyArray, m_usNumScaleKeys);
}

// @fnv 0x00a4e5d0
void NiTransformData::LoadBinary(NiStream& stream)
{
    NiObject::LoadBinary(stream);
    auto read = [&](NiAnimationKey::KeyContent channel, auto replace) {
        unsigned count = 0;
        NiTrackStream::Read(stream, count);
        if (!count)
            return; // An empty record leaves an existing track alone.
        auto type = NiAnimationKey::NOINTERP;
        NiTrackStream::Read(stream, type);
        const unsigned row = channel * FnvKeys::Modes;
        using Create = void* (__cdecl*)(NiStream&, unsigned);
        using Fill = void (__cdecl*)(void*, unsigned, unsigned char);
        auto* keys = FnvKeys::View<Create>{FnvKeys::Create, row}[type](stream, count);
        FnvKeys::View<Fill>{FnvKeys::Fill, row}[type](keys, count, FnvKeys::registry.sizes[row + type]);
        // The PC reads and fills the entire record before clamping the stored count.
        replace(keys, count > 0xffffu ? 0xffffu : count, type);
    };
    read(NiAnimationKey::ROTKEY, [&](void* p, unsigned n, auto t) { ReplaceRotAnim(static_cast<TimedRotationKey*>(p), n, t); });
    read(NiAnimationKey::POSKEY, [&](void* p, unsigned n, auto t) { ReplacePosAnim(static_cast<PositionKeyInterpolator*>(p), n, t); });
    read(NiAnimationKey::FLOATKEY, [&](void* p, unsigned n, auto t) { ReplaceScaleAnim(static_cast<TimedAnimationKey*>(p), n, t); });
}

extern void FUN_00a57630();

// @fnv 0x00a4eaf0
// src: XBOX_PDB 0x00a4eaf0
// pdb: NiFloatsExtraDataPoint3Controller::LinkObject | NiFloatsExtraDataPoint3Controller.obj | debug, upstream name already matches, high
// pdb params: kStream
void NiFloatsExtraDataPoint3Controller_LinkObject()
{
    FUN_00a57630();
}

// @fnv 0x00a4eb00
bool __fastcall RegisterPoint3Controller(NiFloatsExtraDataPoint3Controller* controller, int, NiStream& stream)
{
    return controller->NiSingleInterpController::RegisterStreamables(stream);
}
