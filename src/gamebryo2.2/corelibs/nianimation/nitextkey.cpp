#include "nitextkey_decls.h"
#include "fnv_native_stream_bytes.h"

// @fnv 0x00a578d0
void TimedTextEntry::LoadBinary(NiStream& stream)
{
    FnvStartup::ReadStreamValue(stream, m_fTime);
    if (stream.m_uiNifFileVersion < 0x14010001)
        stream.ReadFixedString(m_kText);
    else
        stream.ReadStringTableEntry(m_kText);
}

// @fnv 0x00a57930
void TimedTextEntry::SaveBinary(NiStream& stream)
{
    FnvStartup::WriteStreamValue(stream, m_fTime);
    stream.WriteFixedString(m_kText);
}
