#include "NiStream.h"
#include "NiSpecularProperty.h"
#include "NiRTTI.h"
#include "NiViewerStrings.h"
#include "fnv_native_stream_bytes.h"
#include <new>

// Both PC construction sites initialize the flag word to zero.
NiSpecularProperty::NiSpecularProperty() throw() : m_uFlags(0) {}

// Shared deleting destructor 0x00a950f0 has no property-specific cleanup.
NiSpecularProperty::~NiSpecularProperty() = default;

// @fnv 0x00a950e0
enum NiProperty::Type NiSpecularProperty::GetType() const
{
    return SPECULAR;
}

// @fnv 0x00a95110
NiObject* NiSpecularProperty::MakeClone(CloningProcess& cloning)
{
    auto* copy = new NiSpecularProperty;
    // 0x00a5d7a0 tail-calls NiObjectNET::CopyMemberData. The clone always
    // owns a separate word, including bits not compared by IsEqual.
    NiObjectNET::CopyMemberData(copy, cloning);
    copy->m_uFlags = m_uFlags;
    return copy;
}

// @fnv 0x00a95160
NiObject* NiSpecularProperty::CreateObject()
{
    try
    {
        return new NiSpecularProperty;
    }
    catch (const std::bad_alloc&)
    {
        // NiMemObject throws where the PC factory returned null.
        return nullptr;
    }
}

// 0x00a95190 is folded with NiShadeProperty's flag reader.
void NiSpecularProperty::LoadBinary(NiStream& stream)
{
    NiProperty::LoadBinary(stream);
    if (stream.m_uiNifFileVersion < 0x0a000102)
        m_uFlags = stream.m_usNiPropertyFlags & 1;
    else
        FnvStartup::ReadStreamValue(stream, m_uFlags);
}

// Slots 20/21 forward to NiObjectNET. Slot 22 (0x00a815c0) always
// writes the complete word separately from the parent data.
void NiSpecularProperty::SaveBinary(NiStream& stream)
{
    NiObjectNET::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_uFlags);
}

// Shared 0x00a9a5b0 compares only the low bit after the base check.
bool NiSpecularProperty::IsEqual(NiObject* object) const
{
    return NiProperty::IsEqual(object) &&
           ((m_uFlags ^ static_cast<NiSpecularProperty*>(object)->m_uFlags) & 1) == 0;
}

// @fnv 0x00a951f0
void NiSpecularProperty::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiProperty::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString("m_bSpec", (m_uFlags & 1) != 0));
}
