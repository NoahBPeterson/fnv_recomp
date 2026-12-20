#pragma once

#include "fnv_native_stream_bytes.h"

// The caller handles the NiCollisionObject link ID and any volume payload.
// A pre-10.0.1.6 record leaves the preexisting collision mode alone. Its
// propagation code is converted separately by slot 39, not during the read.
namespace NiCollisionStream
{
inline bool ReadModes(NiStream& stream, int& propagation, int& collision)
{
    FnvStartup::ReadStreamValue(stream, propagation);
    if (stream.m_uiNifFileVersion >= 0x0a000106)
        FnvStartup::ReadStreamValue(stream, collision);
    unsigned char present;
    FnvStartup::ReadStreamValue(stream, present);
    return present != 0;
}

inline void WriteModes(NiStream& stream, int propagation, int collision, bool present)
{
    FnvStartup::WriteStreamValue(stream, propagation);
    FnvStartup::WriteStreamValue(stream, collision);
    FnvStartup::WriteStreamValue(stream, static_cast<unsigned char>(present));
}

inline bool NeedsLinkFlags(unsigned version)
{
    return version < 0x0a000110;
}

inline void KeepGeometry(unsigned char& flags, int mode)
{
    if (mode == 0 || mode == 1)
        flags |= 0x33;
}

// The return value means the caller must query the owner for geometry.
// Modes 1 and 4 update propagation only and do not dispatch that query.
inline bool ConvertLegacy(unsigned version, int& propagation, int& collision, bool hasVolume)
{
    if (version >= 0x0a000106)
        return false;
    switch (propagation)
    {
    case 0: propagation = 3; break;
    case 1: propagation = 3; return false;
    case 2: propagation = 0; break;
    case 3: propagation = 2; break;
    case 4: propagation = 2; return false;
    default: return false;
    }
    collision = hasVolume ? 2 : 0;
    return true;
}
}
