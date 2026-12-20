// gamebryo2.2/corelibs/nianimation/niposdata.cpp: NiPosData (10 functions)

#include "../../../../include/NiPosData.h"
#include "../../../../include/NiTrackStream.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiRTTI.h"
#include "fnv_animation_keys.h"
#include <windows.h>

static_assert(NiAnimationKey::NUMKEYTYPES == FnvKeys::Modes, "position key registry width");

// The range helpers still use their original local aliases.
class NiPosDataOperations : public NiPosData
{
  public:
    void UpdateKeyRange(float, float);
    void FUN_00a5d510(NiPosDataOperations**);
    void NiPosData_GetSequenceData(float, float, NiPosDataOperations**);

    void IncRefCount()
    {
        InterlockedIncrement((volatile long*)&m_uiRefCount);
    }
    void DecRefCount()
    {
        if (InterlockedDecrement((volatile long*)&m_uiRefCount) == 0)
            DeleteThis();
    }
};

// @fnv 0x00a490e0
// src: XBOX_RETAIL_PDB 0x00a490e0
// pdb: NiPosData::ReplaceAnim | NiPosData.obj | retail, object-file gap fill, high
// pdb params: pkKeys, uiNumKeys, eType
// pdb locals: pfnDeleteFunc
void NiPosData::ReplaceAnim(PositionKeyInterpolator* keys, unsigned count, NiAnimationKey::KeyType type)
{
    if (m_pkKeys) {
        using Release = void (__cdecl*)(void*);
        FnvKeys::View<Release>{FnvKeys::Delete, KeyRow}[m_eType](m_pkKeys);
    }
    SetKeys(keys, count, type);
}

// @fnv 0x00a49240
// pdb: NiPosData::LoadBinary | NiPosData.obj | retail, upstream name already matches, high
// pdb params: stream
// pdb locals: uiNumKeys, pkPosKeys, ePosType, cf, derived
void NiPosData::LoadBinary(NiStream& stream)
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
    ReplaceAnim(static_cast<PositionKeyInterpolator*>(keys), count, type);
}

// @fnv 0x00a49020
// src: EXE 0x00a49020
// pdb: NiPosData::CreateObject | NiPosData.obj | retail, upstream name already matches, high
// pdb locals: pkObject
NiObject* __cdecl NiPosData::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiPosData));
    return storage ? new (storage) NiPosData : nullptr;
}

// @fnv 0x00a48f70
void NiPosDataOperations::UpdateKeyRange(float afArg1, float afArg2)
{
    void* pkKeys = m_pkKeys;
    NiAnimationKey::GuaranteeKeyAtStartAndEnd(NiAnimationKey::POSKEY, m_eType, pkKeys, m_uiNumKeys, afArg1, afArg2);
    m_pkKeys = (PositionKeyInterpolator*)pkKeys;
}

// @fnv 0x00a48fb0
NiPosData::~NiPosData()
{
    if (m_pkKeys) {
        using Release = void (__cdecl*)(void*);
        FnvKeys::View<Release>{FnvKeys::Delete, KeyRow}[m_eType](m_pkKeys);
    }
}

// Unlike ReplaceAnim, the converter's transfer/detach path never deletes the old keys.
// @fnv 0x00a48fe0
void NiPosData::SetKeys(PositionKeyInterpolator* keys, unsigned count, NiAnimationKey::KeyType type)
{
    const bool populated = keys && count;
    m_uiNumKeys = populated ? count : 0;
    m_pkKeys = populated ? keys : nullptr;
    m_eType = populated ? type : NiAnimationKey::NOINTERP;
    m_ucKeySize = populated ? FnvKeys::registry.sizes[KeyRow + type] : 0;
}

// @fnv 0x00a49060
// pdb: NiPosData::IsEqual | NiPosData.obj | retail, object-file gap fill, high
// pdb params: pkObject
// pdb locals: equal, pkData, uiI
bool NiPosData::IsEqual(NiObject* object) const
{
    if (!NiObject::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiPosData*>(object);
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

// @fnv 0x00a49300
void NiPosData::SaveBinary(NiStream& stream)
{
    NiObject::SaveBinary(stream);
    NiTrackStream::Write(stream, m_uiNumKeys);
    if (m_uiNumKeys) {
        NiTrackStream::Write(stream, m_eType);
        using Save = void (__cdecl*)(NiStream&, void*, unsigned);
        FnvKeys::View<Save>{FnvKeys::Save, KeyRow}[m_eType](stream, m_pkKeys, m_uiNumKeys);
    }
}

// @fnv 0x00a49380
void NiPosData::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObject::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiNumKeys", m_uiNumKeys));
}

// @fnv 0x00a49140
// src: XBOX_RETAIL_PDB 0x00a49140
// pdb: NiPosData::GetSequenceData | NiPosData.obj | retail, object-file gap fill, high
// pdb params: fStartTime, fEndTime, aspPosData
// pdb locals: spDeepCopy, spNewData, pkNewKeys, uiNewNumKeys
void NiPosDataOperations::NiPosData_GetSequenceData(float fStartTime, float fEndTime, NiPosDataOperations** aspPosData)
{
    NiPosDataOperations* tmp;
    tmp = 0;
    FUN_00a5d510(&tmp);
    NiPosDataOperations* p = tmp;
    if (p != 0)
    {
        p->IncRefCount();
    }
    if (m_uiNumKeys > 0)
    {
        void* keys = nullptr;
        unsigned count = 0;
        NiAnimationKey::CopySequence(NiAnimationKey::POSKEY, m_eType, m_pkKeys, m_uiNumKeys,
                                     fStartTime, fEndTime, keys, count);
        p->ReplaceAnim(static_cast<PositionKeyInterpolator*>(keys), count, m_eType);
    }
    NiPosDataOperations* old = *aspPosData;
    if (old != p)
    {
        if (old != 0)
        {
            old->DecRefCount();
        }
        *aspPosData = p;
        if (p != 0)
        {
            p->IncRefCount();
        }
    }
    if (p != 0)
    {
        p->DecRefCount();
    }
    if (tmp != 0)
    {
        tmp->DecRefCount();
    }
}
