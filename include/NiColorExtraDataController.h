#pragma once

#include "NiExtraDataController.h"
#include "NiColorExtraData.h"

class StrArr;

// pdb: class NiColorExtraDataController, size 0x40, bases: NiExtraDataController, 0 members
class NiColorExtraDataController : public NiExtraDataController
{
public:
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    virtual void SetInterpolatorForTarget(NiInterpolator* interpolator, unsigned short index) override;
    NiBlendInterpolator* GetBlendInterpolator(unsigned short index, bool managerControlled,
                                             bool accumulateAnimations, float threshold, unsigned char size) override;
    bool ControlsTransform(NiInterpolator* interpolator, unsigned short index) const override;

    void SynchronizePoseInterpolator(NiInterpolator* pkInterp, unsigned short usIndex);
    void* CreatePoseInterpolator(unsigned short usIndex);
    void AppendString(StrArr* pkStrings);

};
