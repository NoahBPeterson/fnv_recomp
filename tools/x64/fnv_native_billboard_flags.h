#pragma once
#include "fnv_native_stream_bytes.h"

namespace FnvNif {
inline unsigned short ReadBillboardFlags(NiStream& stream)
{
    unsigned short flags;
    if (stream.m_uiNifFileVersion < 0x0a000102)
    {
        flags = stream.m_usNiAVObjectFlags;
        if (stream.m_uiNifFileVersion < 0x04020003)
            flags = static_cast<unsigned short>(((flags & 0xe000u) << 1) | (flags & 0x1fffu));
        flags >>= 6;
    }
    else
        FnvStartup::ReadStreamValue(stream, flags);
    return static_cast<unsigned short>(flags | 8u);
}

inline void WriteBillboardFlags(NiStream& stream, unsigned short flags)
{
    FnvStartup::WriteStreamValue(stream, flags);
}
}
