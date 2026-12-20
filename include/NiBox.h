#pragma once

#include "NiPoint3.h"
#include <cstddef>

class NiBox
{
public:
    NiPoint3 m_kCenter;
    NiPoint3 m_akAxis[3];
    float m_afExtent[3];

    void LoadBinary(NiStream& stream);
    void SaveBinary(NiStream& stream);
    bool operator==(const NiBox& other) const;
    void ComputeFromPoints(unsigned short count, const NiPoint3* points);
};

static_assert(sizeof(NiBox) == 0x3c && offsetof(NiBox, m_akAxis) == 0xc &&
              offsetof(NiBox, m_afExtent) == 0x30, "PC NiBox layout");
