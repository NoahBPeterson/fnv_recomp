#pragma once

#include "NiExtraDataController.h"

// pdb: class NiFloatExtraDataController, size 0x40, bases: NiExtraDataController, 0 members
class NiFloatExtraDataController : public NiExtraDataController
{
public:
    virtual void Update(NiUpdateData& UpdateData);
    NiInterpolator* GetInterpolatorAtIndex(unsigned short index) override;
    void SetInterpolatorForTarget(NiInterpolator* interpolator, unsigned short index) override;
    NiBlendInterpolator* GetBlendInterpolator(unsigned short index, bool managerControlled,
                                             bool accumulateAnimations, float threshold, unsigned char size) override;
    bool ControlsTransform(NiInterpolator* interpolator, unsigned short index) const override;
};
