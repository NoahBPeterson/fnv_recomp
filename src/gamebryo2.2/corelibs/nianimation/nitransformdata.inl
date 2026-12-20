#include "../../../../include/NiQuaternion.h"

// @fnv 0x00a6dc00
// Unit inverse is conjugation; unlike Negate it preserves the scalar component.
NiQuaternion NiQuaternion::UnitInverse(const NiQuaternion& value)
{
    return NiQuaternion(value.m_fW, -value.m_fX, -value.m_fY, -value.m_fZ);
}
