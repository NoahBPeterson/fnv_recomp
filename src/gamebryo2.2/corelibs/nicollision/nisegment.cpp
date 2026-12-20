#include "NiSegment.h"

// @fnv 0x00eb6090
NiPoint3 NiSegment::GetPoint(float parameter) const
{
    NiPoint3 offset = m_kDirection;
    offset *= parameter;
    offset += m_kOrigin;
    return offset;
}

// @fnv 0x00eb60e0
bool NiSegment::operator==(const NiSegment& other) const
{
    return m_kOrigin.x == other.m_kOrigin.x && m_kOrigin.y == other.m_kOrigin.y &&
           m_kOrigin.z == other.m_kOrigin.z && m_kDirection.x == other.m_kDirection.x &&
           m_kDirection.y == other.m_kDirection.y && m_kDirection.z == other.m_kDirection.z;
}

// @fnv 0x00eae690
bool NiCapsule::operator==(const NiCapsule& other) const
{
    return m_kSegment == other.m_kSegment && m_fRadius == other.m_fRadius;
}

#include "NiSegmentDistance.inl"
