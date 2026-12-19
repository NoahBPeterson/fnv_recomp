#pragma once

#include "NiDefaultBound.h"

// Both geometry updates and alpha sorting use the shared NiMain fallback.
inline const NiBound& NiGeometry::GetBoundingVolume() const
{
    return m_kWorldBound ? *reinterpret_cast<const NiBound*>(m_kWorldBound) : DAT_011f4288;
}
