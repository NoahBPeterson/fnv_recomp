#pragma once

#include "NiPSysModifierCtlr.h"
#include "StrArr.h"

// pdb: class NiPSysModifierBoolCtlr, size 0x40, bases: NiPSysModifierCtlr, 0 members
class NiPSysModifierBoolCtlr : public NiPSysModifierCtlr
{
public:
    NiPSysModifierBoolCtlr() throw();
    NiInterpolator* GetInterpolatorAtIndex(unsigned short index) override;
    void SetInterpolatorForTarget(NiInterpolator* interpolator, unsigned short index) override;
    NiBlendInterpolator* GetBlendInterpolator(unsigned short index, bool managerControlled,
                                             bool accumulateAnimations, float threshold, unsigned char size) override;
    bool ControlsTransform(NiInterpolator* interpolator, unsigned short index) const override;

    virtual void vf60(bool* value);
    virtual void vf61(int value);

    void AppendModifierInfo(StrArr* strings);
};
