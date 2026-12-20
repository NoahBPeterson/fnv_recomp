#include "NiTexturingProperty.h"

// @fnv 0x0060aeb0
void NiTexturingProperty::SetBaseMapFilterMode(FilterMode mode)
{
    Map* baseMap;
    baseMap = m_kMaps.GetAt(0);

    if (baseMap == 0)
    {
        baseMap = new Map;
        m_kMaps.SetAt(0, baseMap);
    }

    baseMap->SetFilterMode(mode);
}

// @fnv 0x004f3200
void NiTexturingProperty::SetBaseMapClampMode(ClampMode eMode)
{
    Map* baseMap;
    baseMap = m_kMaps.GetAt(0);

    if (baseMap == 0)
    {
        baseMap = new Map;
        m_kMaps.SetAt(0, baseMap);
    }

    baseMap->SetClampMode(eMode);
}
