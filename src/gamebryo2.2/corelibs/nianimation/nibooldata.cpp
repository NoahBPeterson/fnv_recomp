// Gamebryo boolean animation tracks. The controller owns the data object;
// this object owns its key array. Both NiBoolData and NiVisData use this type.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "nibooldata_decls.h"
#undef FNV64_NIPOINTER_INLINE_BODIES

// @fnv 0x00a53a50
void NiBoolData::LoadBinary(NiStream& stream)
{
    NiObject::LoadBinary(stream);
    unsigned count = 0;
    NiTrackStream::Read(stream, count);
    if (!count)
        return; // No key type and no replacement in the original empty-record path.

    auto type = NiAnimationKey::STEPKEY;
    if (stream.m_uiNifFileVersion >= 0x0a010068)
        NiTrackStream::Read(stream, type);
    m_ucKeySize = FnvKeys::registry.sizes[NiBoolTrack::Start + type];
    using Create = void* (__cdecl*)(NiStream&, unsigned);
    using Fill = void (__cdecl*)(void*, unsigned, unsigned char);
    auto* keys = NiBoolTrack::Op<Create>(FnvKeys::Create, type)(stream, count);
    NiBoolTrack::Op<Fill>(FnvKeys::Fill, type)(keys, count, m_ucKeySize);
    ReplaceAnim(static_cast<BooleanKey*>(keys), count, type);
}

// @fnv 0x00a538b0
void NiBoolData::ReplaceAnim(BooleanKey* keys, unsigned count, NiAnimationKey::KeyType type)
{
    if (m_pkKeys)
        NiBoolTrack::Op<void (__cdecl*)(void*)>(FnvKeys::Delete, m_eType)(m_pkKeys);

    const bool populated = keys && count;
    m_uiNumKeys = populated ? count : 0;
    m_pkKeys = populated ? keys : nullptr;
    m_eType = populated ? type : NiAnimationKey::NOINTERP;
    m_ucKeySize = populated ? FnvKeys::registry.sizes[NiBoolTrack::Start + type] : 0;
}

// @fnv 0x00a537a0
void NiBoolData::GuaranteeKeysAtStartAndEnd(float start, float end)
{
    void* keys = m_pkKeys;
    NiAnimationKey::GuaranteeKeyAtStartAndEnd(NiAnimationKey::BOOLKEY, m_eType, keys, m_uiNumKeys, start, end);
    m_pkKeys = static_cast<BooleanKey*>(keys);
}

// @fnv 0x00a53ba0
void NiBoolData::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObject::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiNumKeys", m_uiNumKeys));
}

// @fnv 0x00a53830
bool NiBoolData::IsEqual(NiObject* object) const
{
    if (!NiObject::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiBoolData*>(object);
    if (m_uiNumKeys != other->m_uiNumKeys || m_eType != other->m_eType || m_ucKeySize != other->m_ucKeySize)
        return false;

    using Equal = bool (__cdecl*)(const void*, const void*);
    auto equal = NiBoolTrack::Op<Equal>(FnvKeys::Equal, m_eType);
    auto* a = reinterpret_cast<const unsigned char*>(m_pkKeys);
    auto* b = reinterpret_cast<const unsigned char*>(other->m_pkKeys);
    for (unsigned i = 0; i < m_uiNumKeys; ++i)
        if (!equal(a + i * m_ucKeySize, b + i * m_ucKeySize))
            return false;
    return true;
}

// @fnv 0x00a53b20
void NiBoolData::SaveBinary(NiStream& stream)
{
    NiObject::SaveBinary(stream);
    NiTrackStream::Write(stream, m_uiNumKeys);
    if (m_uiNumKeys) {
        NiTrackStream::Write(stream, m_eType);
        using Save = void (__cdecl*)(NiStream&, void*, unsigned);
        NiBoolTrack::Op<Save>(FnvKeys::Save, m_eType)(stream, m_pkKeys, m_uiNumKeys);
    }
}

// @fnv 0x00a53910
void NiBoolData::GetSequenceData(float start, float end, NiPointer<NiBoolData>& output)
{
    NiPointer<NiObject> original;
    ResolveObjectPointer(original);
    NiPointer<NiBoolData> copy(static_cast<NiBoolData*>(original.m_pObject));
    if (m_uiNumKeys) {
        void* keys = nullptr;
        unsigned count = 0;
        NiAnimationKey::CopySequence(NiAnimationKey::BOOLKEY, m_eType, m_pkKeys, m_uiNumKeys,
                                     start, end, keys, count);
        copy->ReplaceAnim(static_cast<BooleanKey*>(keys), count, m_eType);
    }
    output = copy;
}
