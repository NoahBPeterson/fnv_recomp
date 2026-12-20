
#include "NiTextKeyExtraData.h"
#include "NiExtraDataViewer.h"
#include "nitextkey_decls.h"
#include "fnv_native_allocator.h"
#include "fnv_native_extra_types.h"
#include "fnv_native_stream_bytes.h"
#include <cstdio>
#include <cstring>

const NiRTTI NiTextKeyExtraData::ms_RTTI("NiTextKeyExtraData", &FnvNif::kExtra);

// @fnv 0x00a46b10
bool NiTextKeyExtraData::RegisterStreamables(NiStream& stream)
{
    if (!NiExtraData::RegisterStreamables(stream))
        return false;
    for (unsigned i = 0; i < m_uiNumKeys; ++i)
        stream.RegisterFixedString(m_pKeys[i].m_kText);
    return true;
}

// @fnv 0x00a46b50
// The array constructor initializes the text handle; the stream supplies time.
TimedTextEntry::TimedTextEntry() = default;

// @fnv 0x00a46b60
const NiRTTI* NiTextKeyExtraData::GetRTTI() const { return &ms_RTTI; }

// @fnv 0x00a46b70
NiObject* NiTextKeyExtraData::CreateObject() { return new NiTextKeyExtraData; }

// @fnv 0x00a46bb0
bool NiTextKeyExtraData::IsEqual(NiObject* other) const
{
    // The PC comparison bypasses NiExtraData's name check.
    if (!NiObject::IsEqual(other))
        return false;
    const auto* data = static_cast<const NiTextKeyExtraData*>(other);
    if (m_uiNumKeys != data->m_uiNumKeys)
        return false;
    for (unsigned i = 0; i < m_uiNumKeys; ++i)
        if (m_pKeys[i].m_fTime != data->m_pKeys[i].m_fTime ||
            m_pKeys[i].m_kText.m_kHandle != data->m_pKeys[i].m_kText.m_kHandle)
            return false;
    return true;
}

// @fnv 0x00a46cf0
void NiTextKeyExtraData::SaveBinary(NiStream& stream)
{
    NiExtraData::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_uiNumKeys);
    for (unsigned i = 0; i < m_uiNumKeys; ++i)
        m_pKeys[i].SaveBinary(stream);
}

// @fnv 0x00a46d50
// @fnv 0x00a46ed0 (compiler-generated deleting destructor)
NiTextKeyExtraData::~NiTextKeyExtraData() { delete[] m_pKeys; }

// @fnv 0x00a46da0
NiObject* NiTextKeyExtraData::MakeClone(CloningProcess& cloning)
{
    auto* copy = new NiTextKeyExtraData;
    CopyMembers(copy, cloning);
    return copy;
}

// @fnv 0x00a46ef0
void NiTextKeyExtraData::GetViewerStrings(NiViewerStringsArray* strings)
{
    GetExtraDataViewerStrings(*this, strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiNumKeys", m_uiNumKeys));
    for (unsigned i = 0; i < m_uiNumKeys; ++i)
    {
        char* time = NiGetViewerString_00a7d550("Time", m_pKeys[i].m_fTime);
        char* text = NiGetViewerString_00a7d5e0("Text", m_pKeys[i].m_kText.m_kHandle);
        if (time && text)
        {
            const auto bytes = static_cast<unsigned>(std::strlen(time) + std::strlen(text) + 4);
            auto* pair = static_cast<char*>(_NiMalloc_00aa1070(bytes));
            if (pair)
            {
                std::snprintf(pair, bytes, "%s : %s", time, text);
                AppendViewerString(*strings, NiGetViewerString_00a7d5e0("TextKey", pair));
                _NiFree_00aa10f0(pair);
            }
        }
        _NiFree_00aa10f0(time);
        _NiFree_00aa10f0(text);
    }
}
