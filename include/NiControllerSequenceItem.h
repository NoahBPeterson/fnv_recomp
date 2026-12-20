#pragma once

#include "NiLayoutCheck.h"
#include "NiPointer.h"
#include <stddef.h>

class NiInterpolator;
class NiInterpController;
class NiBlendInterpolator;

// A sequence retains the interpolator and controller, but borrows the blend.
// The blend slot is reset on detach. The following byte is what SaveBinary writes.
class NiControllerSequence__InterpArrayItem
{
public:
    NiPointer<NiInterpolator> m_spControllerInterpolator;
    NiPointer<NiInterpController> m_spInterpController;
    NiBlendInterpolator* m_pkBlendInterpolator;
    unsigned char m_ucBlendIndex;
    unsigned char m_ucArrayItemID;
    unsigned char trailing[2];
};

FNV_NI_LAYOUT_CHECK(SequenceItemSize, sizeof(NiControllerSequence__InterpArrayItem), 0x10, 0x20);
FNV_NI_LAYOUT_CHECK(SequenceItemController, offsetof(NiControllerSequence__InterpArrayItem, m_spInterpController), 4, 8);
FNV_NI_LAYOUT_CHECK(SequenceItemBlend, offsetof(NiControllerSequence__InterpArrayItem, m_pkBlendInterpolator), 8, 16);
FNV_NI_LAYOUT_CHECK(SequenceItemIndex, offsetof(NiControllerSequence__InterpArrayItem, m_ucBlendIndex), 12, 24);
FNV_NI_LAYOUT_CHECK(SequenceItemID, offsetof(NiControllerSequence__InterpArrayItem, m_ucArrayItemID), 13, 25);
