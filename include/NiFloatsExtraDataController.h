#pragma once

#include "NiExtraDataController.h"
#include "NiFixedString.h"

// pdb: class NiFloatsExtraDataController, size 0x48, bases: NiExtraDataController, 2 members
class NiFloatsExtraDataController : public NiExtraDataController
{
public:
    void LoadBinary(NiStream& stream) override;
    virtual bool IsEqual(NiObject* pkObject) const;

    NiInterpolator* GetInterpolatorAtIndex(unsigned short index) override;
    void SetInterpolatorForTarget(NiInterpolator* interpolator, unsigned short index) override;
    NiBlendInterpolator* GetBlendInterpolator(unsigned short index, bool managerControlled,
                                             bool accumulateAnimations, float threshold, unsigned char size) override;
    bool ControlsTransform(NiInterpolator* interpolator, unsigned short index) const override;

    int m_iFloatsExtraDataIndex;
    NiFixedString m_kCtlrID;
};
