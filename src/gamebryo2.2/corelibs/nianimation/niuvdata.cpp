// NiUVData owns four float tracks. Controllers share the object, not copies of the keys.
#include "../../../../include/NiUVData.h"
#include "../../../../include/NiTrackStream.h"
#include "../../../../include/NiViewerStrings.h"
#include "fnv_animation_keys.h"
#include <stdexcept>

namespace {
using Release = void (__cdecl*)(void*);
using Create = void* (__cdecl*)(NiStream&, unsigned);
using Fill = void (__cdecl*)(void*, unsigned, unsigned char);
using Save = void (__cdecl*)(NiStream&, const void*, unsigned);
using Equal = bool (__cdecl*)(const void*, const void*);

// Float keys occupy row zero of the shared PC animation tables.
void release(unsigned char* keys, unsigned type)
{
    if (keys)
        FnvKeys::View<Release>{FnvKeys::Delete, 0}[type](keys);
}

void replace(unsigned& count, unsigned char*& keys, unsigned& type, unsigned char& stride,
             void* incoming, unsigned length, unsigned mode)
{
    release(keys, type);
    const bool present = incoming && length;
    count = present ? length : 0;
    keys = present ? static_cast<unsigned char*>(incoming) : nullptr;
    type = present ? mode : 0;
    stride = present ? FnvKeys::registry.sizes[mode] : 0;
}

using Replace = void (NiUVData::*)(void*, unsigned, unsigned);

void readTrack(NiStream& stream, NiUVData& data, unsigned char& stride, Replace assign)
{
    unsigned count = 0;
    NiTrackStream::Read(stream, count);
    if (!count)
        return; // PC 00a453a0 skips empty groups even if this object has old keys.

    unsigned type = 0;
    NiTrackStream::Read(stream, type);
    if (type >= FnvKeys::Modes || !FnvKeys::registry.registered[type])
        throw std::runtime_error("Unregistered UV float key type");
    auto create = FnvKeys::View<Create>{FnvKeys::Create, 0}[type];
    auto fill = FnvKeys::View<Fill>{FnvKeys::Fill, 0}[type];
    if (!create || !fill)
        throw std::runtime_error("Unsupported UV float key type");
    stride = FnvKeys::registry.sizes[type];
    void* keys = create(stream, count);
    fill(keys, count, stride);
    (data.*assign)(keys, count, type);
}

void writeTrack(NiStream& stream, unsigned count, const void* keys, unsigned type)
{
    NiTrackStream::Write(stream, count);
    if (count) {
        NiTrackStream::Write(stream, type);
        FnvKeys::View<Save>{FnvKeys::Save, 0}[type](stream, keys, count);
    }
}

bool equalTrack(const unsigned char* a, const unsigned char* b, unsigned count, unsigned type, unsigned char stride)
{
    if (!count)
        return true;
    auto equal = FnvKeys::View<Equal>{FnvKeys::Equal, 0}[type];
    for (unsigned i = 0; i < count; ++i, a += stride, b += stride)
        if (!equal(a, b))
            return false;
    return true;
}
}

// @fnv 0x00a45010
const NiRTTI* NiUVData::GetRTTI() const { return &ms_RTTI; }

// @fnv 0x00a45020
// PC 00a45200 adds sized deletion after the four owned tracks are released.
NiUVData::~NiUVData()
{
    release(m_pkUOffsetKeys, m_eUOffsetType);
    release(m_pkVOffsetKeys, m_eVOffsetType);
    release(m_pkUTilingKeys, m_eUTilingType);
    release(m_pkVTilingKeys, m_eVTilingType);
}

// @fnv 0x00a45220
void NiUVData::ReplaceUOffsetAnim(void* keys, unsigned count, unsigned type)
{
    replace(m_uiNumUOffsetKeys, m_pkUOffsetKeys, m_eUOffsetType, m_ucUOffsetSize, keys, count, type);
}

// @fnv 0x00a45280
void NiUVData::ReplaceVOffsetAnim(void* keys, unsigned count, unsigned type)
{
    replace(m_uiNumVOffsetKeys, m_pkVOffsetKeys, m_eVOffsetType, m_ucVOffsetSize, keys, count, type);
}

// @fnv 0x00a452e0
void NiUVData::ReplaceUTilingAnim(void* keys, unsigned count, unsigned type)
{
    replace(m_uiNumUTilingKeys, m_pkUTilingKeys, m_eUTilingType, m_ucUTilingSize, keys, count, type);
}

// @fnv 0x00a45340
void NiUVData::ReplaceVTilingAnim(void* keys, unsigned count, unsigned type)
{
    replace(m_uiNumVTilingKeys, m_pkVTilingKeys, m_eVTilingType, m_ucVTilingSize, keys, count, type);
}

// @fnv 0x00a453a0
void NiUVData::LoadBinary(NiStream& stream)
{
    NiObject::LoadBinary(stream);
    readTrack(stream, *this, m_ucUOffsetSize, &NiUVData::ReplaceUOffsetAnim);
    readTrack(stream, *this, m_ucVOffsetSize, &NiUVData::ReplaceVOffsetAnim);
    readTrack(stream, *this, m_ucUTilingSize, &NiUVData::ReplaceUTilingAnim);
    readTrack(stream, *this, m_ucVTilingSize, &NiUVData::ReplaceVTilingAnim);
}

// @fnv 0x00a45610
void NiUVData::SaveBinary(NiStream& stream)
{
    NiObject::SaveBinary(stream);
    writeTrack(stream, m_uiNumUOffsetKeys, m_pkUOffsetKeys, m_eUOffsetType);
    writeTrack(stream, m_uiNumVOffsetKeys, m_pkVOffsetKeys, m_eVOffsetType);
    writeTrack(stream, m_uiNumUTilingKeys, m_pkUTilingKeys, m_eUTilingType);
    writeTrack(stream, m_uiNumVTilingKeys, m_pkVTilingKeys, m_eVTilingType);
}

// @fnv 0x00a45090
bool NiUVData::IsEqual(NiObject* object) const
{
    if (!NiObject::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiUVData*>(object);
    // The PC checks all four descriptors before visiting keys. The last
    // offsets and tilings cache playback state, not the animation itself.
    if (m_uiNumUOffsetKeys != other->m_uiNumUOffsetKeys || m_eUOffsetType != other->m_eUOffsetType ||
        m_uiNumVOffsetKeys != other->m_uiNumVOffsetKeys || m_eVOffsetType != other->m_eVOffsetType ||
        m_uiNumUTilingKeys != other->m_uiNumUTilingKeys || m_eUTilingType != other->m_eUTilingType ||
        m_uiNumVTilingKeys != other->m_uiNumVTilingKeys || m_eVTilingType != other->m_eVTilingType ||
        m_ucUOffsetSize != other->m_ucUOffsetSize || m_ucVOffsetSize != other->m_ucVOffsetSize ||
        m_ucUTilingSize != other->m_ucUTilingSize || m_ucVTilingSize != other->m_ucVTilingSize)
        return false;
    return equalTrack(m_pkUOffsetKeys, other->m_pkUOffsetKeys, m_uiNumUOffsetKeys, m_eUOffsetType, m_ucUOffsetSize) &&
           equalTrack(m_pkVOffsetKeys, other->m_pkVOffsetKeys, m_uiNumVOffsetKeys, m_eVOffsetType, m_ucVOffsetSize) &&
           equalTrack(m_pkUTilingKeys, other->m_pkUTilingKeys, m_uiNumUTilingKeys, m_eUTilingType, m_ucUTilingSize) &&
           equalTrack(m_pkVTilingKeys, other->m_pkVTilingKeys, m_uiNumVTilingKeys, m_eVTilingType, m_ucVTilingSize);
}

// @fnv 0x00a457d0
void NiUVData::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObject::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    // The diagnostic text groups by axis, unlike the stream.
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiNumUOffsetKeys", m_uiNumUOffsetKeys));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiNumUTilingKeys", m_uiNumUTilingKeys));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiNumVOffsetKeys", m_uiNumVOffsetKeys));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiNumVTilingKeys", m_uiNumVTilingKeys));
}
