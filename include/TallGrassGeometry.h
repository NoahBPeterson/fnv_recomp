#pragma once
#include "NiTriShape.h"
#include "NiTriStrips.h"
#include "NiBound.h"

// PC tables 010BCC90 and 010BCDC8. Their viewer slots differ in which
// geometry parent supplies the inherited lines. Neither is a spline viewer.
class TallGrassTriStrips : public NiTriStrips
{
public:
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    unsigned short SetCount(unsigned short count);

    unsigned short m_usInstanceCount;
    NiBound m_kLocalBound;
};

class TallGrassTriShape : public NiTriShape
{
public:
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    unsigned short m_usInstanceCount;
    NiBound m_kLocalBound;
};

#if defined(_M_IX86)
static_assert(offsetof(TallGrassTriStrips, m_usInstanceCount) == 0xc4 &&
              offsetof(TallGrassTriStrips, m_kLocalBound) == 0xc8 && sizeof(TallGrassTriStrips) == 0xd8);
static_assert(offsetof(TallGrassTriShape, m_usInstanceCount) == 0xc4 &&
              offsetof(TallGrassTriShape, m_kLocalBound) == 0xc8 && sizeof(TallGrassTriShape) == 0xd8);
#endif
