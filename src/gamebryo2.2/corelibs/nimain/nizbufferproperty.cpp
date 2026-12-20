#include "NiStream.h"
#include "NiZBufferProperty.h"
#include "NiRTTI.h"
#include "NiViewerStrings.h"
#include "fnv_native_stream_bytes.h"

// PC 0109b7fc: the low bits enable testing and writing. Test function
// 3 (less or equal) is the default. The remaining flags are streamed.
// @fnv 0x00a5f4d0
NiZBufferProperty::NiZBufferProperty() throw() : m_usFlags(0x0f) {}

NiZBufferProperty::~NiZBufferProperty() = default;

// @fnv 0x00a5f480
bool NiZBufferProperty::IsEqual(NiObject* other) const
{
    return NiProperty::IsEqual(other) &&
           ((m_usFlags ^ static_cast<NiZBufferProperty*>(other)->m_usFlags) & 0x3f) == 0;
}

// @fnv 0x00a5f510
NiObject* NiZBufferProperty::MakeClone(CloningProcess& cloning)
{
    if (!m_spControllers)
    {
        NiObject::CopyMemberData(this, cloning);
        return this;
    }
    auto* copy = new NiZBufferProperty;
    NiObjectNET::CopyMemberData(copy, cloning);
    copy->m_usFlags = m_usFlags;
    return copy;
}

// @fnv 0x00a5f580
void NiZBufferProperty::LoadBinary(NiStream& stream)
{
    NiProperty::LoadBinary(stream);
    if (stream.m_uiNifFileVersion < 0x0a000102)
        m_usFlags = stream.m_usNiPropertyFlags & 3;
    else
        FnvStartup::ReadStreamValue(stream, m_usFlags);

    // A separate 32-bit comparison function existed only in this range.
    if (stream.m_uiNifFileVersion >= 0x04010005 && stream.m_uiNifFileVersion < 0x14010002)
    {
        unsigned test;
        FnvStartup::ReadStreamValue(stream, test);
        m_usFlags = static_cast<unsigned short>((m_usFlags & 0xffc3) | (test << 2));
    }
}

// PC 00a815c0 is shared with the other single-word properties.
void NiZBufferProperty::SaveBinary(NiStream& stream)
{
    NiObjectNET::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_usFlags);
}

// @fnv 0x00a5f640
void NiZBufferProperty::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiProperty::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString("m_bZTest", (m_usFlags & 1) != 0));
    AppendViewerString(*strings, NiGetViewerString("m_bZWrite", (m_usFlags & 2) != 0));
    static const char* const tests[] = {
        "TEST_ALWAYS", "TEST_LESS", "TEST_EQUAL", "TEST_LESSEQUAL",
        "TEST_GREATER", "TEST_NOTEQUAL", "TEST_GREATEREQUAL", "TEST_NEVER"
    };
    const unsigned test = (m_usFlags >> 2) & 0xf;
    AppendViewerString(*strings, NiGetViewerString_00a7d5e0("Test Function", tests[test]));
}
