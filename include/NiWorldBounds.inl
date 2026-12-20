#include "NiAVObject.h"
#include "NiDefaultBound.h"

// PC 0x0043d450 returns the shared bound itself when the pointer at
// +0x20 is null. Reading it must not allocate or attach a new bound.
NiBound& NiAVObject::GetBoundingVolume()
{
    return m_kWorldBound ? *reinterpret_cast<NiBound*>(m_kWorldBound) : DAT_011f4288;
}

const NiBound& NiAVObject::GetBoundingVolume() const
{
    return m_kWorldBound ? *reinterpret_cast<const NiBound*>(m_kWorldBound) : DAT_011f4288;
}

const NiBound& NiAVObject::NiAVObject_GetWorldBound() const
{
    return GetBoundingVolume();
}
