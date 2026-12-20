// gamebryo2.2/corelibs/nianimation/nicolordata.cpp: NiColorData (9 functions)
#define FNV64_NIPOINTER_INLINE_BODIES
#include "nicolordata_decls.h"
#include "../../../../include/NiPointer.h"
#undef FNV64_NIPOINTER_INLINE_BODIES
#include "../../../../include/NiRefObject_inline.h"
#include "../../../../include/NiTrackStream.h"
#include "../../../../include/NiViewerStrings.h"
#include "fnv_animation_keys.h"

static_assert(NiAnimationKey::NUMKEYTYPES == FnvKeys::Modes, "color key registry width");

// @fnv 0x00a3d0e0
void NiColorData::GuaranteeKeysAtStartAndEnd(float start, float end)
{
    void* keys = m_pkKeys;
    NiAnimationKey::GuaranteeKeyAtStartAndEnd(NiAnimationKey::COLORKEY, m_eType, keys, m_uiNumKeys, start, end);
    m_pkKeys = static_cast<ColorAnimationKey*>(keys);
}

// @fnv 0x00a3d120
// pdb: NiColorData::~NiColorData | NiColorData.obj | debug, call graph, medium
// pdb locals: pfnDeleteFunc
NiColorData::~NiColorData()
{
    if (m_pkKeys) {
        using Release = void (__cdecl*)(void*);
        FnvKeys::View<Release>{FnvKeys::Delete, KeyRow}[m_eType](m_pkKeys);
    }
}

// @fnv 0x00a3d150
// pdb: NiColorData::CreateObject | NiColorData.obj | retail, object-file run extension, low
// pdb locals: pkObject
// Like the constructor at 0052D0E0, the PC factory leaves the stride byte untouched.
NiObject* __cdecl NiColorData::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiColorData));
    return storage ? new (storage) NiColorData : nullptr;
}

// @fnv 0x00a3d190
// pdb: NiColorData::IsEqual | NiColorData.obj | retail, vtable slot, high
// pdb params: pkObject
// pdb locals: equal, pkData, uiI
bool NiColorData::IsEqual(NiObject* object) const
{
    if (!NiObject::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiColorData*>(object);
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

// @fnv 0x00a3d210
// src: XBOX_RETAIL_PDB 0x00a3d210
// pdb: NiColorData::ReplaceAnim | NiColorData.obj | retail, call graph (shared callers), high
// pdb params: pkKeys, uiNumKeys, eType
// pdb locals: pfnDeleteFunc
void NiColorData::ReplaceAnim(ColorAnimationKey* keys, unsigned count, NiAnimationKey::KeyType type)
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

// @fnv 0x00a3d270
// src: XBOX_RETAIL_PDB 0x00a3d270
// pdb: NiColorData::GetSequenceData | NiColorData.obj | retail, object-file gap fill, high
// pdb params: fStartTime, fEndTime, aspColorData
// pdb locals: spDeepCopy, spNewData, pkNewKeys, uiNewNumKeys
void NiColorData::GetSequenceData(float start, float end, NiPointer<NiColorData>& output)
{
    NiPointer<NiObject> deepCopy;
    NiObject::ResolveObjectPointer(deepCopy);
    NiPointer<NiColorData> copy(static_cast<NiColorData*>(deepCopy.m_pObject));
    if (m_uiNumKeys) {
        void* keys = nullptr;
        unsigned count = 0;
        NiAnimationKey::CopySequence(NiAnimationKey::COLORKEY, m_eType, m_pkKeys, m_uiNumKeys,
                                     start, end, keys, count);
        copy->ReplaceAnim(static_cast<ColorAnimationKey*>(keys), count, m_eType);
    }
    output = copy;
}

// @fnv 0x00a3d370
// pdb: NiColorData::LoadBinary | NiColorData.obj | retail, vtable slot, high
// pdb params: stream
// pdb locals: uiNumKeys, eColorType, pkColorKeys, cf
void NiColorData::LoadBinary(NiStream& stream)
{
    NiObject::LoadBinary(stream);
    unsigned count = 0;
    NiTrackStream::Read(stream, count);
    if (!count)
        return; // An empty record leaves an existing track unchanged.

    auto type = NiAnimationKey::NOINTERP;
    NiTrackStream::Read(stream, type);
    using Create = void* (__cdecl*)(NiStream&, unsigned);
    auto* keys = FnvKeys::View<Create>{FnvKeys::Create, KeyRow}[type](stream, count);
    // Color keys have no derived fields: the PC goes straight to ReplaceAnim.
    ReplaceAnim(static_cast<ColorAnimationKey*>(keys), count, type);
}

// @fnv 0x00a3d410
// pdb: NiColorData::SaveBinary | NiColorData.obj | retail, vtable slot, high
// pdb params: stream
// pdb locals: sf
void NiColorData::SaveBinary(NiStream& stream)
{
    NiObject::SaveBinary(stream);
    NiTrackStream::Write(stream, m_uiNumKeys);
    if (m_uiNumKeys) {
        NiTrackStream::Write(stream, m_eType);
        using Save = void (__cdecl*)(NiStream&, void*, unsigned);
        FnvKeys::View<Save>{FnvKeys::Save, KeyRow}[m_eType](stream, m_pkKeys, m_uiNumKeys);
    }
}

// @fnv 0x00a3d490
// pdb: NiColorData::GetViewerStrings | NiColorData.obj | retail, vtable slot, high
// pdb params: pStrings
void NiColorData::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObject::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiNumKeys", m_uiNumKeys));
}
