#include "NiStream.h"
#include "NiVertexColorProperty.h"
#include "NiRTTI.h"
#include "NiViewerStrings.h"
#include "fnv_native_stream_bytes.h"
#include "fnv_native_viewer_strings.inl"
#include <new>

// @fnv 0x00a5f1e0
NiVertexColorProperty::NiVertexColorProperty() throw() : m_uiObjectFlags(8) {}

// 0x00a950f0: the shared deleting destructor only tears down the base
// before optional sized deallocation.
NiVertexColorProperty::~NiVertexColorProperty() = default;

// @fnv 0x00a5f280
NiObject* NiVertexColorProperty::CreateObject()
{
    // The PC factory returns null if allocation fails. The native
    // NiMemObject allocator reports that condition as std::bad_alloc.
    try
    {
        return new NiVertexColorProperty;
    }
    catch (const std::bad_alloc&)
    {
        return nullptr;
    }
}

// @fnv 0x00a5f210
NiObject* NiVertexColorProperty::MakeClone(CloningProcess& cloning)
{
    if (!m_spControllers)
    {
        // Unanimated vertex colors share the original, even when alpha
        // properties are being forced to clone.
        NiObject::CopyMemberData(this, cloning);
        return this;
    }

    auto* copy = new NiVertexColorProperty;
    NiObjectNET::CopyMemberData(copy, cloning);
    copy->m_uiObjectFlags = m_uiObjectFlags;
    return copy;
}

// @fnv 0x00a5f090
bool NiVertexColorProperty::IsEqual(NiObject* object) const
{
    if (!NiProperty::IsEqual(object))
        return false;
    const auto* other = static_cast<NiVertexColorProperty*>(object);
    // Only the source mode (0x30) and lighting mode (0x08) participate.
    return ((m_uiObjectFlags ^ other->m_uiObjectFlags) & 0x38) == 0;
}

// @fnv 0x00a5f2b0
void NiVertexColorProperty::LoadBinary(NiStream& stream)
{
    NiProperty::LoadBinary(stream);
    if (stream.m_uiNifFileVersion < 0x0a000102)
        m_uiObjectFlags = stream.m_usNiPropertyFlags & 7;
    else
        FnvStartup::ReadStreamValue(stream, m_uiObjectFlags);

    if (stream.m_uiNifFileVersion < 0x14010002)
    {
        // These versions have two additional 32-bit fields. The PC clears
        // each destination mask, then ORs the shifted value into the word.
        unsigned source;
        FnvStartup::ReadStreamValue(stream, source);
        m_uiObjectFlags = static_cast<unsigned short>((m_uiObjectFlags & 0xffcf) | (source << 4));
        unsigned lighting;
        FnvStartup::ReadStreamValue(stream, lighting);
        m_uiObjectFlags = static_cast<unsigned short>((m_uiObjectFlags & 0xfff7) | (lighting << 3));
    }
}

// Slots 20/21 inherit NiObjectNET's link and registration routines. Slot
// 22 shares 0x00a815c0 with NiShadeProperty and writes just the full word.
void NiVertexColorProperty::SaveBinary(NiStream& stream)
{
    NiObjectNET::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_uiObjectFlags);
}

// @fnv 0x00a5f0d0
char* BuildSourceString(const char* prefix, int mode)
{
    static const char* const names[] = {"SOURCE_IGNORE", "SOURCE_EMISSIVE", "SOURCE_AMB_DIFF"};
    const auto index = static_cast<unsigned>(mode);
    return FormatViewerText(prefix, 0x1a, "%s = %s",
                            index < sizeof(names) / sizeof(*names) ? names[index] : "UNKNOWN!!!");
}

// @fnv 0x00a5f160
char* BuildLightingEnumString(const char* prefix, unsigned mode)
{
    static const char* const names[] = {"LIGHTING_E", "LIGHTING_E_A_D"};
    return FormatViewerText(prefix, 0x1a, "%s = %s",
                            mode < sizeof(names) / sizeof(*names) ? names[mode] : "UNKNOWN!!!");
}

// @fnv 0x00a5f3a0
void NiVertexColorProperty::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiProperty::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, BuildSourceString("Source Mode", (m_uiObjectFlags >> 4) & 3));
    AppendViewerString(*strings, BuildLightingEnumString("Lighting Mode", (m_uiObjectFlags >> 3) & 1));
}
