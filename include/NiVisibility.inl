// Visibility on a PC NiAVObject lives in the low bit of m_uFlags (+30).
// These helpers take a mask, not the bit index used by flagSet.
#include "NiAVObject.h"

// @fnv 0x0043b370
void NiAVObject::SetBit(bool value, unsigned int mask)
{
    if (value)
        m_uFlags |= mask;
    else
        m_uFlags &= ~mask;
}

// @fnv 0x00456630
bool NiAVObject::HasAnyFlags(unsigned int mask) const
{
    return (m_uFlags & mask) != 0;
}

// @fnv 0x00450f90
void NiAVObject::SetAppCulled(bool value)
{
    SetBit(value, APP_CULLED);
}

// @fnv 0x00456610
bool NiAVObject::GetAppCulled_00456610()
{
    return HasAnyFlags(APP_CULLED);
}
