#pragma once

#include "NiPSysModifierCtlr.h"

// pdb: class NiPSysModifierFloatCtlr, size 0x40, bases: NiPSysModifierCtlr, 0 members
class NiPSysModifierFloatCtlr : public NiPSysModifierCtlr
{
public:
    NiPSysModifierFloatCtlr();
    virtual ~NiPSysModifierFloatCtlr();

    virtual void LinkObject(NiStream& kStream) override;
    virtual void GetValue(float* value);
    virtual void SetTargetVal61(float fVal);

    void SetTargetValue(float fValue);
    void GetTargetValue(float& rfValue);
    void UpdateController(float& UpdateData);
    NiInterpolator* GetInterpolatorAtIndex(unsigned short index) override;
    void SetInterpolatorForTarget(NiInterpolator* interpolator, unsigned short index) override;
    NiBlendInterpolator* GetBlendInterpolator(unsigned short index, bool managerControlled,
                                             bool accumulateAnimations, float threshold, unsigned char size) override;
    bool ControlsTransform(NiInterpolator* interpolator, unsigned short index) const override;
};

