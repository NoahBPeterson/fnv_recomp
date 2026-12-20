// PC Gamebryo map and property implementation. Included by the game unit
// and built as a separate member of the Win32 Scene archive.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiPointer.h"
#include "NiStream.h"
#include "NiBinaryStream.h"
#include "NiTexturingProperty.h"
#include "NiTextureTransform.h"
#include "NiCloningProcess.h"
#include "NiRTTI.h"
#include "NiViewerStrings.h"
#include "NiTextureViewerStrings.h"
#include "NiMemObject.h"
#include "MemoryManager.h"
#include "fnv_native_viewer_strings.inl"
#include "NiTextureMapArrays.inl"

inline unsigned int NiStream::GetFileVersion() const
{
    return m_uiNifFileVersion;
}
inline NiBinaryStream* NiStream::GetBinaryStream()
{
    return m_pkIstr;
}
inline NiBinaryStream* TexturingOutputStream(NiStream& stream)
{
    return stream.m_pkOstr;
}
template <class T> inline void ReadBinaryValue(NiStream& stream, T& value)
{
    stream.GetBinaryStream()->Read(&value, sizeof(T));
}

// Inline bodies of the shared texture-map declarations.
inline NiTexturingProperty::Map::TexturePtr::TexturePtr(NiTexture* pkTexture) : m_pObject(pkTexture)
{
}
// @fnv 0x00a69dd0
NiTexturingProperty::Map::Map() : Map(nullptr, 0, WRAP_S_WRAP_T, FILTER_BILERP, nullptr)
{}
void* NiTexturingProperty::Map::operator new(size_t n)
{
    return g_memoryManager.Allocate(n);
}
void NiTexturingProperty::Map::SetClampMode(ClampMode mode)
{
    unsigned int flags = m_uFlags;
    m_uFlags = static_cast<unsigned short>((flags & ~0x3000) | (mode << 12));
}
void NiTexturingProperty::Map::SetFilterMode(FilterMode eFilterMode)
{
    m_uFlags = static_cast<unsigned short>((m_uFlags & ~0x0f00) | (eFilterMode << 8));
}
void NiTexturingProperty::Map::SetTextureIndex(unsigned int i)
{
    m_uFlags = static_cast<unsigned short>((m_uFlags & ~0xff) | i);
}
NiTexturingProperty::ShaderMap::ShaderMap(unsigned int id) : m_uiID(id)
{
}

void NiTexturingProperty::SetApplyMode(ApplyMode mode)
{
    m_uFlags = static_cast<unsigned short>((m_uFlags & ~0xe) | (mode << 1));
}
inline void NiTexturingProperty::SetMultiTexture(bool multi)
{
    if (multi)
        m_uFlags |= 1;
    else
        m_uFlags &= ~1;
}
inline void NiTexturingProperty::UpdateMultiTexture()
{
    unsigned int size = m_kMaps.m_usSize;
    for (unsigned int i = 1; i < size; ++i)
        if (m_kMaps.m_pBase[i])
        {
            SetMultiTexture(true);
            return;
        }
    SetMultiTexture(false);
}
inline void SetMapAt(NiTPrimitiveArray<NiTexturingProperty::Map*>& maps, unsigned int i, NiTexturingProperty::Map*& map)
{
    maps.SetAt(i, map);
}

#if defined(_M_IX86)
FNV_NI_LAYOUT_CHECK(NiTexturingProperty_x86_size, sizeof(NiTexturingProperty), 0x30, 0x30);
FNV_NI_LAYOUT_CHECK(NiTextureMap_x86_size, sizeof(NiTexturingProperty::Map), 0x10, 0x10);
FNV_NI_LAYOUT_CHECK(NiTexturingProperty_x86_maps, offsetof(NiTexturingProperty, m_kMaps), 0x1c, 0x1c);
FNV_NI_LAYOUT_CHECK(NiTexturingProperty_x86_shaders, offsetof(NiTexturingProperty, m_pkShaderMaps), 0x2c, 0x2c);
#endif

// Loads the texturing property from a stream: apply mode, map array, optional shader maps, then calls UpdateMultiTexture.
// @fnv 0x00a6ad60
// pdb: NiTexturingProperty::LoadBinary | NiTexturingProperty.obj | retail, upstream name already matches, high
// pdb params: kStream
// pdb locals: uiListSize, uiRealListSize, eApply, i, pkTemp, uiArrayIndex, bHasMap
void NiTexturingProperty::LoadBinary(NiStream& stream)
{
    NiProperty::LoadBinary(stream);
    if (stream.GetFileVersion() < 0x14010002)
    {
        ApplyMode mode;
        ReadBinaryValue(stream, mode);
        SetApplyMode(mode);
    }
    else
    {
        ReadBinaryValue(stream, m_uFlags);
        m_uFlags &= ~0xff0;
    }
    unsigned int count;
    ReadBinaryValue(stream, count);
    unsigned int size = count;
    if (stream.GetFileVersion() < 0x14020005 && size > 6)
        size += 2;
    m_kMaps.SetSize(size);
    if (stream.GetFileVersion() < 0x0303000d)
        stream.SetLinkIDCount(count + 1);
    else
        stream.SetLinkIDCount(count);
    for (unsigned int i = 0; i < count; ++i)
    {
        // Before 4.1.0.0 the PC normalizes a 32-bit value to 0/1. Later
        // records pass the unsigned byte unchanged into the link block.
        Map* map = nullptr;
        unsigned int index = i;
        unsigned char exists;
        if (stream.GetFileVersion() < 0x04010000)
        {
            unsigned int presence;
            ReadBinaryValue(stream, presence);
            exists = (presence != 0);
        }
        else
            ReadBinaryValue(stream, exists);
        if (stream.GetFileVersion() < 0x0303000d)
        {
            if (i >= 5)
            {
                stream.SetLinkIDCount(0);
                index++;
            }
        }
        else if (i == 5)
        {
            stream.SetLinkIDCount(exists);
            if (exists)
            {
                map = new BumpMap;
                map->LoadBinary(stream);
            }
            SetMapAt(m_kMaps, 5, map);
            continue;
        }
        else if (i == 7 && stream.GetFileVersion() >= 0x14020005)
        {
            stream.SetLinkIDCount(exists);
            if (exists)
            {
                map = new ParallaxMap;
                map->LoadBinary(stream);
            }
            SetMapAt(m_kMaps, 7, map);
            continue;
        }
        stream.SetLinkIDCount(exists);
        if (exists)
        {
            map = new Map;
            map->LoadBinary(stream);
        }
        m_kMaps.SetAtGrow(index, map);
    }
    if (stream.GetFileVersion() >= 0x05000011)
    {
        ReadBinaryValue(stream, count);
        stream.SetLinkIDCount(count);
        if (count)
        {
            m_pkShaderMaps = new NiTPrimitiveArray<ShaderMap*>(count);
            for (unsigned int i = 0; i < count; ++i)
            {
                unsigned char exists;
                ReadBinaryValue(stream, exists);
                stream.SetLinkIDCount(exists);
                ShaderMap* map = 0;
                if (exists)
                {
                    ShaderMap* pLoadedShaderMap = new ShaderMap;
                    pLoadedShaderMap->LoadBinary(stream);
                    map = pLoadedShaderMap;
                }
                m_pkShaderMaps->SetAt(i, map);
            }
        }
    }
    UpdateMultiTexture();
}

// @fnv 0x00a6b410
// pdb: NiTexturingProperty::_SDMInit | NiTexturingProperty.obj | retail, string-set bridge, high
void NiTexturingProperty::SDMInit()
{
    ms_pDefaultProperty = new NiTexturingProperty;
    InitializeMapNames();
}

// Reads a texture map's clamp mode, filter mode, texture index, and optional transform from the stream based on its version.
// @fnv 0x00a6b640
// pdb: NiTexturingProperty::Map::LoadBinary | NiTexturingProperty.obj | retail, upstream name already matches, high
// pdb params: kStream
// pdb locals: eFilter, eClamp, uiTexCoord, sLandK, abManual, bTextureTransform
void NiTexturingProperty::Map::LoadBinary(NiStream& stream)
{
    // PC A645B0 queues the texture link; the linking pass consumes it later.
    stream.ReadLinkID();
    if (stream.GetFileVersion() < 0x14010002)
    {
        {
            ClampMode clamp;
            ReadBinaryValue(stream, clamp);
            SetClampMode(clamp);
        }
        {
            FilterMode filter;
            ReadBinaryValue(stream, filter);
            SetFilterMode(filter);
        }
        unsigned int index;
        ReadBinaryValue(stream, index);
        SetTextureIndex(index);
    }
    else
        ReadBinaryValue(stream, m_uFlags);
    if (stream.GetFileVersion() < 0x0a030004)
    {
        unsigned short unused;
        ReadBinaryValue(stream, unused);
        ReadBinaryValue(stream, unused);
    }
    if (stream.GetFileVersion() < 0x04010010)
    {
        unsigned short unused;
        ReadBinaryValue(stream, unused);
    }
    if (stream.GetFileVersion() >= 0x0a00010a)
    {
        m_pkTextureTransform = 0;
        unsigned char hasTransform;
        ReadBinaryValue(stream, hasTransform);
        if (hasTransform == 1)
        {
            m_pkTextureTransform = new TextureMapTransform;
            m_pkTextureTransform->LoadBinary(stream);
        }
    }
}

// @fnv 0x00a69e00
NiTexturingProperty::Map::Map(NiTexture* texture, unsigned int index, ClampMode clamp,
                               FilterMode filter, TextureMapTransform* transform)
    : m_uFlags(0), m_spTexture(texture), m_pkTextureTransform(transform)
{
    if (texture)
        texture->NiRefObject::IncRefCount();
    SetClampMode(clamp);
    SetFilterMode(filter);
    SetTextureIndex(index);
}

// Slot 3 of 0109C4EC. This PC body also folds with unrelated returns of 3.
// @fnv 0x00a6a000
unsigned int NiTexturingProperty::ShaderMap::GetClassID()
{
    return 3;
}

// @fnv 0x00b6f470
unsigned int NiTexturingProperty::BumpMap::GetClassID()
{
    return 1;
}

// @fnv 0x00c1ba40
unsigned int NiTexturingProperty::ParallaxMap::GetClassID()
{
    return 2;
}

// @fnv 0x00a6a140
const NiRTTI* NiTexturingProperty::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a6c610
NiObject* NiTexturingProperty::MakeClone(CloningProcess& cloning)
{
    if (!m_spControllers)
    {
        NiObject::CopyMemberData(this, cloning);
        return this;
    }

    auto* copy = new NiTexturingProperty;
    CopyMemberData(copy, cloning);
    return copy;
}

// Allocates a string and formats prefix with a texture address-mode suffix selected by mode, defaulting to UNKNOWN!!!.
// @fnv 0x00a69b90
// pdb: NiTexturingProperty::GetViewerString | NiTexturingProperty.obj | retail, string-set bridge, high
// pdb params: pcPrefix, eMode
// pdb locals: pcString, uiLen
char* BuildTextureAddressModeString(const char* pcPrefix, int eMode)
{
    static const char* const names[] = {
        "CLAMP_S_CLAMP_T", "CLAMP_S_WRAP_T", "WRAP_S_CLAMP_T", "WRAP_S_WRAP_T"
    };
    return FormatViewerText(pcPrefix, 20, "%s = %s",
                            static_cast<unsigned>(eMode) < NiTexturingProperty::CLAMP_MAX_MODES
                                ? names[eMode] : "UNKNOWN!!!");
}

// Allocates a string sized to pcPrefix plus 30 and formats it as "<pcPrefix> = FILTER_..." based on eMode, defaulting to UNKNOWN!!!.
// @fnv 0x00a69c50
// pdb: NiTexturingProperty::GetViewerString | NiTexturingProperty.obj | retail, string-set bridge, high
// pdb params: pcPrefix, eMode
// pdb locals: pcString, uiLen
char* BuildFilterModeString(const char* pcPrefix, unsigned int eMode)
{
    static const char* const names[] = {
        "FILTER_NEAREST", "FILTER_BILERP", "FILTER_TRILERP", "FILTER_NEAREST_MIPNEAREST",
        "FILTER_NEAREST_MIPLERP", "FILTER_BILERP_MIPNEAREST", "FILTER_ANISO", "FILTER_MAGLERP_MINANISO"
    };
    return FormatViewerText(pcPrefix, 30, "%s = %s",
                            eMode < NiTexturingProperty::FILTER_MAX_MODES ? names[eMode] : "UNKNOWN!!!");
}

// @fnv 0x00a6ad40
NiObject* NiTexturingProperty::CreateObject()
{
    return new NiTexturingProperty;
}

// Initializes the map's luma scale/offset and bump matrix fields to their default values.
// @fnv 0x00a69fb0
NiTexturingProperty::BumpMap::BumpMap() throw()
    : m_fLumaScale(1.0f), m_fLumaOffset(0.0f), m_fBumpMat00(0.5f), m_fBumpMat01(0.0f), m_fBumpMat10(0.0f),
      m_fBumpMat11(0.5f)
{}

// @fnv 0x00a6a560
// pdb: NiTexturingProperty::RegisterStreamables | NiTexturingProperty.obj | retail, upstream name already matches, high
// pdb params: kStream
// pdb locals: i, pkMap
bool NiTexturingProperty::RegisterStreamables(NiStream& stream)
{
    if (!NiObjectNET::RegisterStreamables(stream))
    {
        return false;
    }
    for (unsigned int i = 0; i < m_kMaps.m_usSize; ++i)
    {
        NiTexturingProperty::Map* map = m_kMaps.m_pBase[i];
        if (map != 0)
        {
            NiTexture* tex = map->m_spTexture.m_pObject;
            if (tex != 0)
            {
                tex->RegisterStreamables(stream);
            }
        }
    }
    if (m_pkShaderMaps != 0)
    {
        for (unsigned int j = 0; j < m_pkShaderMaps->m_usSize; ++j)
        {
            NiTexturingProperty::Map* map = m_pkShaderMaps->m_pBase[j];
            if (map != 0)
            {
                NiTexture* tex = map->m_spTexture.m_pObject;
                if (tex != 0)
                {
                    tex->RegisterStreamables(stream);
                }
            }
        }
    }
    return true;
}

// @fnv 0x00a6aa40
NiTexturingProperty::NiTexturingProperty()
    : m_uFlags(0), m_kMaps(9, 1), m_pkShaderMaps(nullptr)
{
    for (unsigned i = 0; i < 9; ++i)
        m_kMaps.SetAt(i, nullptr);
    SetApplyMode(APPLY_MODULATE);
}

inline unsigned int NiBinaryWrite(NiBinaryStream* pkStr, const void* pvBuffer, unsigned int uiBytes)
{
    unsigned int uiSize = uiBytes;
    return pkStr->BinaryWrite(pvBuffer, uiBytes, &uiSize, 1);
}

template <class T> inline void SerializeValue(NiStream& kStream, const T& value)
{
    NiBinaryWrite(TexturingOutputStream(kStream), &value, sizeof(T));
}


// Saves the base map array and optional shader map array to the stream, writing a count and a presence flag plus data for each map.
// @fnv 0x00a6b250
// pdb: NiTexturingProperty::SaveBinary | NiTexturingProperty.obj | retail, object-file gap fill, high
// pdb params: kStream
// pdb locals: uiListSize, i, pkMap, bHasMap
void NiTexturingProperty::SaveBinary(NiStream& kStream)
{
    NiObjectNET::SaveBinary(kStream);

    SerializeValue(kStream, m_uFlags);

    unsigned int uiNumMaps = m_kMaps.m_usSize;
    SerializeValue(kStream, uiNumMaps);
    unsigned int i;
    for (i = 0; i < uiNumMaps; i++)
    {
        NiTexturingProperty::Map* pkMap = m_kMaps.m_pBase[i];
        bool bMap = (pkMap != 0);
        SerializeValue(kStream, bMap);
        if (bMap)
            pkMap->SaveBinary(kStream);
    }

    if (m_pkShaderMaps)
    {
        uiNumMaps = m_pkShaderMaps->m_usSize;
        SerializeValue(kStream, uiNumMaps);
        for (i = 0; i < uiNumMaps; i++)
        {
            NiTexturingProperty::ShaderMap* pkMap = m_pkShaderMaps->m_pBase[i];
            bool bMap = (pkMap != 0);
            SerializeValue(kStream, bMap);
            if (bMap)
                pkMap->SaveBinary(kStream);
        }
    }
    else
    {
        uiNumMaps = 0;
        SerializeValue(kStream, uiNumMaps);
    }
}

// @fnv 0x00a6b830
void NiTexturingProperty::Map::SaveBinary(NiStream& stream)
{
    stream.SaveLinkID(m_spTexture.m_pObject);
    SerializeValue(stream, m_uFlags);
    const unsigned char hasTransform = m_pkTextureTransform != nullptr;
    SerializeValue(stream, hasTransform);
    if (hasTransform)
        m_pkTextureTransform->SaveBinary(stream);
}

// Shader IDs and parallax offsets share PC stream routines (one 4-byte
// component), but their comparisons use different types.
// @fnv 0x00a6b8c0
void NiTexturingProperty::BumpMap::LoadBinary(NiStream& stream)
{
    Map::LoadBinary(stream);
    ReadBinaryValue(stream, m_fLumaScale);
    ReadBinaryValue(stream, m_fLumaOffset);
    ReadBinaryValue(stream, m_fBumpMat00);
    ReadBinaryValue(stream, m_fBumpMat01);
    ReadBinaryValue(stream, m_fBumpMat10);
    ReadBinaryValue(stream, m_fBumpMat11);
}

// @fnv 0x00a6b9a0
void NiTexturingProperty::BumpMap::SaveBinary(NiStream& stream)
{
    Map::SaveBinary(stream);
    SerializeValue(stream, m_fLumaScale);
    SerializeValue(stream, m_fLumaOffset);
    SerializeValue(stream, m_fBumpMat00);
    SerializeValue(stream, m_fBumpMat01);
    SerializeValue(stream, m_fBumpMat10);
    SerializeValue(stream, m_fBumpMat11);
}

// @fnv 0x00a6ba80
void NiTexturingProperty::ShaderMap::LoadBinary(NiStream& stream)
{
    Map::LoadBinary(stream);
    ReadBinaryValue(stream, m_uiID);
}

// @fnv 0x00a6bac0
void NiTexturingProperty::ShaderMap::SaveBinary(NiStream& stream)
{
    Map::SaveBinary(stream);
    SerializeValue(stream, m_uiID);
}

// @fnv 0x00a6ba80
void NiTexturingProperty::ParallaxMap::LoadBinary(NiStream& stream)
{
    Map::LoadBinary(stream);
    ReadBinaryValue(stream, m_fOffset);
}

// @fnv 0x00a6bac0
void NiTexturingProperty::ParallaxMap::SaveBinary(NiStream& stream)
{
    Map::SaveBinary(stream);
    SerializeValue(stream, m_fOffset);
}

// Map equality is not virtual: the property selects the comparison by slot.
// @fnv 0x00a69e60
bool NiTexturingProperty::Map::IsEquivalent(const Map& other) const
{
    auto* texture = m_spTexture.m_pObject;
    auto* rhs = other.m_spTexture.m_pObject;
    if (texture ? !texture->IsEqual(rhs) : rhs != nullptr)
        return false;
    if (m_uFlags != other.m_uFlags)
        return false;
    if (!m_pkTextureTransform || !other.m_pkTextureTransform)
        return m_pkTextureTransform == other.m_pkTextureTransform;
    return !m_pkTextureTransform->IsDifferent(*other.m_pkTextureTransform);
}

// @fnv 0x00a69ed0
bool NiTexturingProperty::BumpMap::IsEquivalent(const BumpMap& other) const
{
    return Map::IsEquivalent(other) &&
           m_fLumaScale == other.m_fLumaScale &&
           m_fLumaOffset == other.m_fLumaOffset &&
           m_fBumpMat00 == other.m_fBumpMat00 &&
           m_fBumpMat01 == other.m_fBumpMat01 &&
           m_fBumpMat10 == other.m_fBumpMat10 &&
           m_fBumpMat11 == other.m_fBumpMat11;
}

// @fnv 0x00a69f50
bool NiTexturingProperty::ShaderMap::IsEquivalent(const ShaderMap& other) const
{
    return Map::IsEquivalent(other) &&
           m_uiID == other.m_uiID;
}

// @fnv 0x00a69f80
bool NiTexturingProperty::ParallaxMap::IsEquivalent(const ParallaxMap& other) const
{
    return Map::IsEquivalent(other) &&
           m_fOffset == other.m_fOffset;
}

// @fnv 0x00a6a0b0
NiTexturingProperty::~NiTexturingProperty()
{
    for (unsigned i = 0; i < m_kMaps.m_usSize; ++i)
        delete m_kMaps.m_pBase[i];

    if (m_pkShaderMaps)
    {
        for (unsigned i = 0; i < m_pkShaderMaps->m_usSize; ++i)
            delete m_pkShaderMaps->m_pBase[i];
        delete m_pkShaderMaps;
    }
    // The embedded m_kMaps and NiProperty destructors follow automatically.
}

// @fnv 0x00a6a5f0
bool NiTexturingProperty::IsEqual(NiObject* other) const
{
    if (!NiProperty::IsEqual(other))
        return false;
    const auto& rhs = *static_cast<const NiTexturingProperty*>(other);
    if (m_uFlags != rhs.m_uFlags || m_kMaps.m_usSize != rhs.m_kMaps.m_usSize)
        return false;
    for (unsigned i = 0; i < m_kMaps.m_usSize; ++i)
    {
        const Map* a = m_kMaps.m_pBase[i];
        const Map* b = rhs.m_kMaps.m_pBase[i];
        if (!a || !b)
        {
            if (a != b)
                return false;
            continue;
        }
        if (i == 5)
        {
            if (!static_cast<const BumpMap*>(a)->IsEquivalent(*static_cast<const BumpMap*>(b)))
                return false;
        }
        else if (i == 7)
        {
            if (!static_cast<const ParallaxMap*>(a)->IsEquivalent(*static_cast<const ParallaxMap*>(b)))
                return false;
        }
        else if (!a->IsEquivalent(*b))
            return false;
    }

    if (!m_pkShaderMaps || !rhs.m_pkShaderMaps)
        return m_pkShaderMaps == rhs.m_pkShaderMaps;
    if (m_pkShaderMaps->m_usSize != rhs.m_pkShaderMaps->m_usSize)
        return false;
    for (unsigned i = 0; i < m_pkShaderMaps->m_usSize; ++i)
    {
        const ShaderMap* a = m_pkShaderMaps->m_pBase[i];
        const ShaderMap* b = rhs.m_pkShaderMaps->m_pBase[i];
        if (a ? (!b || !a->IsEquivalent(*b)) : b != nullptr)
            return false;
    }
    return true;
}

// Appends the property name, apply mode, and per-map details (texture, clamp/filter mode, coord index) for each texture and shader map to strings.
// @fnv 0x00a6bdd0
// pdb: NiTexturingProperty::GetViewerStrings | NiTexturingProperty.obj | retail, string-set bridge, high
// pdb params: pkStrings
// pdb locals: acPrefix2, uiListSize, i, pkMap, acPrefix, pkBump, pkParallax, acBuf
void NiTexturingProperty::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiProperty::GetViewerStrings(strings);
    auto append = [strings](const char* line) { AppendViewerString(*strings, line); };
    append(NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    append(NiGetViewerString_00a7d4d0("ApplyMode ", (m_uFlags >> 1) & 7));

    // A6BDD0 uses identical packed fields for ordinary and shader maps.
    auto describe = [&](const Map& map) {
        append(NiGetViewerString_00a7d5a0("m_spTexture ", map.m_spTexture.m_pObject));
        append(BuildTextureAddressModeString("Clamp Mode ", (map.m_uFlags >> 12) & 3));
        append(BuildFilterModeString("Filter Mode", (map.m_uFlags >> 8) & 15));
        append(NiGetViewerString_00a7d510("Texture Coord Index ", map.m_uFlags & 0xff));
    };
    static const char* const labels[] = {
        "MultiTexture Base Map", "MultiTexture Dark Map", "MultiTexture Detail Map",
        "MultiTexture Gloss Map", "MultiTexture Glow Map", "MultiTexture Bump Map",
        "MultiTexture Normal Map", "MultiTexture Parallax Map"
    };
    for (unsigned i = 0; i < m_kMaps.m_usSize; ++i)
    {
        const Map* map = m_kMaps.m_pBase[i];
        if (!map)
            continue;
        if (i < 8)
            append(NiGetViewerString_00a7d510(labels[i], i));
        else
        {
            char label[64];
            std::snprintf(label, sizeof(label), "MultiTexture Decal Map %d", static_cast<int>(i - 8));
            append(NiGetViewerString_00a7d510(label, i));
        }
        if (i == 5)
        {
            const auto& bump = *static_cast<const BumpMap*>(map);
            append(NiGetViewerString_00a7d550("m_fLumaScale", bump.m_fLumaScale));
            append(NiGetViewerString_00a7d550("m_fLumaOffset", bump.m_fLumaOffset));
            append(NiGetViewerString_00a7d550("m_fBumpMat00", bump.m_fBumpMat00));
            append(NiGetViewerString_00a7d550("m_fBumpMat01", bump.m_fBumpMat01));
            append(NiGetViewerString_00a7d550("m_fBumpMat10", bump.m_fBumpMat10));
            append(NiGetViewerString_00a7d550("m_fBumpMat11", bump.m_fBumpMat11));
        }
        else if (i == 7)
            append(NiGetViewerString_00a7d550("m_fParallaxOffset", static_cast<const ParallaxMap*>(map)->m_fOffset));
        describe(*map);
    }
    if (!m_pkShaderMaps)
        return;
    for (unsigned j = 0; j < m_pkShaderMaps->m_usSize; ++j)
    {
        const ShaderMap* map = m_pkShaderMaps->m_pBase[j];
        if (!map)
            continue;
        append(NiGetViewerString_00a7d510("Shader Map", j));
        append(NiGetViewerString_00a7d510("m_uiID", map->m_uiID));
        describe(*map);
    }
}

// Constructs a parallax map, initializing m_fParallaxOffset to 0.5f.
// @fnv 0x00a6a010
// pdb: NiTexturingProperty::ParallaxMap::ParallaxMap | NiTexturingProperty.obj | debug, call graph, high
NiTexturingProperty::ParallaxMap::ParallaxMap() throw() : m_fOffset(0.5f)
{}

// PC 4DC540 / 66B0D0 and A6A240 use the same ownership order.
static void AssignMapTexture(NiTexturingProperty::Map& map, NiTexture* texture)
{
    auto*& current = map.m_spTexture.m_pObject;
    if (texture == current)
        return;
    if (current)
        current->NiRefObject::DecRefCount();
    current = texture;
    if (current)
        current->NiRefObject::IncRefCount();
}

// @fnv 0x005b8fc0
// pdb: NiTexturingProperty::SetBaseTexture | TESScriptFunctions.obj
void NiTexturingProperty::SetBaseTexture(NiTexture* texture)
{
    Map* base = m_kMaps.GetAt(0);
    if (!base)
    {
        base = new Map;
        m_kMaps.SetAt(0, base);
    }
    AssignMapTexture(*base, texture);
}

inline void IncrementTexturingMapCount(NiTexturingProperty* property)
{
    property->m_uFlags = (property->m_uFlags & 0xf00f) |
        (((((property->m_uFlags >> 4) & 255) + 1) << 4));
}

// @fnv 0x00a6a240
// pdb: NiTexturingProperty::LinkObject | NiTexturingProperty.obj | retail, object-file run extension, low
// pdb params: kStream
// pdb locals: uiSize, i, pkParallaxMap, pkNormalMap, uiShift, ui
void NiTexturingProperty::LinkObject(NiStream& stream)
{
    NiObjectNET::LinkObject(stream);
    unsigned int count = stream.GetLinkID();
    unsigned int i;
    m_uFlags &= 0xf00f;
    for (i = 0; i < count; ++i)
    {
        if (stream.GetLinkID())
        {
            NiTexturingProperty::Map*& map = m_kMaps.m_pBase[i];
            AssignMapTexture(*map, static_cast<NiTexture*>(stream.GetLoadedObject()));
            if (i >= 8)
                IncrementTexturingMapCount(this);
        }
    }
    if (stream.GetFileVersion() < 0x14020005)
    {
        NiTexturingProperty::Map* pFirstMap = 0;
        NiTexturingProperty::Map* pSecondMap = 0;
        if (m_kMaps.m_usSize > 6)
            pFirstMap = m_kMaps.m_pBase[6];
        if (m_kMaps.m_usSize > 7)
            pSecondMap = m_kMaps.m_pBase[7];
        if (pFirstMap || pSecondMap)
        {
            unsigned int added = 0;
            if (pFirstMap)
                added++;
            if (pSecondMap)
                added++;
            if ((m_uFlags & 0xff0) > 0 && added != 0)
            {
                for (unsigned int j = m_kMaps.m_usSize - 1; j >= 8; --j)
                {
                    Map* previous = m_kMaps.m_pBase[j];
                    m_kMaps.SetAtGrow(added + j, previous);
                }
            }
            if (pFirstMap)
            {
                m_kMaps.SetAtGrow(8, pFirstMap);
                NiTexturingProperty::Map* empty = 0;
                m_kMaps.SetAt(6, empty);
                IncrementTexturingMapCount(this);
            }
            else
            {
                NiTexturingProperty::Map* empty = 0;
                m_kMaps.SetAt(8, empty);
            }
            if (pSecondMap)
            {
                m_kMaps.SetAtGrow(9, pSecondMap);
                NiTexturingProperty::Map* empty = 0;
                m_kMaps.SetAt(7, empty);
                IncrementTexturingMapCount(this);
            }
            else if (added == 2)
            {
                NiTexturingProperty::Map* empty = 0;
                m_kMaps.SetAt(9, empty);
            }
        }
    }
    if (stream.GetFileVersion() >= 0x5000011)
    {
        count = stream.GetLinkID();
        for (i = 0; i < count; ++i)
        {
            if (stream.GetLinkID())
            {
                NiTexturingProperty::ShaderMap*& map = m_pkShaderMaps->m_pBase[i];
                AssignMapTexture(*map, static_cast<NiTexture*>(stream.GetLoadedObject()));
            }
        }
    }
}

// Slot 3 of the PC base map table (0109C4C4).
// @fnv 0x00e7cd40
unsigned int NiTexturingProperty::Map::GetClassID()
{
    return 0;
}

// @fnv 0x00a69b40
void NiTexturingProperty::SetMultiTexture(Map* map)
{
    if (map)
        SetMultiTexture(true);
    else
        UpdateMultiTexture(); // scan all slots except the base map
}

// @fnv 0x00a6a150
void NiTexturingProperty::SetDecalMap(unsigned index, Map* map)
{
    const unsigned slot = 8 + index;
    Map* old = slot < m_kMaps.m_usSize ? m_kMaps.m_pBase[slot] : nullptr;
    if (slot >= m_kMaps.m_usMaxSize)
        m_kMaps.SetSize(slot + m_kMaps.m_usGrowBy);

    if (map && !old)
        IncrementTexturingMapCount(this);
    else if (!map && old)
    {
        const unsigned count = ((m_uFlags >> 4) & 0xff) - 1;
        m_uFlags = static_cast<unsigned short>((m_uFlags & 0xf00f) | (count << 4));
    }
    m_kMaps.SetAt(slot, map);
    delete old;
    SetMultiTexture(map);
}

// @fnv 0x00a6bb00
void NiTexturingProperty::CopyMemberData(NiTexturingProperty* dst, CloningProcess& cloning)
{
    NiObjectNET::CopyMemberData(dst, cloning);
    dst->m_uFlags = m_uFlags;
    dst->m_kMaps.SetSize(m_kMaps.m_usSize);
    for (unsigned i = 0; i < m_kMaps.m_usSize; ++i)
    {
        Map* source = m_kMaps.m_pBase[i];
        if (!source)
            continue;
        Map* copy;
        if (i == 5)
            copy = new BumpMap(*static_cast<BumpMap*>(source));
        else if (i == 7)
            copy = new ParallaxMap(*static_cast<ParallaxMap*>(source));
        else
            copy = new Map(*source);
        dst->m_kMaps.SetAtGrow(i, copy);
    }

    if (!m_pkShaderMaps)
        return;
    if (!dst->m_pkShaderMaps)
        dst->m_pkShaderMaps = new NiTPrimitiveArray<ShaderMap*>;
    dst->m_pkShaderMaps->SetSize(m_pkShaderMaps->m_usSize);
    for (unsigned i = 0; i < m_pkShaderMaps->m_usSize; ++i)
        if (auto* source = m_pkShaderMaps->m_pBase[i])
            dst->m_pkShaderMaps->SetAtGrow(i, new ShaderMap(*source));
}

void NiTexturingProperty::Map::operator delete(void* memory)
{
    g_memoryManager.Deallocate(memory);
}

NiTexturingProperty::Map::~Map()
{
    g_memoryManager.Deallocate(m_pkTextureTransform);
    if (m_spTexture.m_pObject)
        m_spTexture.m_pObject->NiRefObject::DecRefCount();
}

// PC A6A9F0 is the compiler-emitted scalar deleting destructor.
