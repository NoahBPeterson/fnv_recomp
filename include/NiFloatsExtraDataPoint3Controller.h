#pragma once

#include "NiExtraDataController.h"
#include "NiFixedString.h"

// pdb: class NiFloatsExtraDataPoint3Controller, size 0x48, bases: NiExtraDataController, 2 members
class NiFloatsExtraDataPoint3Controller : public NiExtraDataController
{
public:
    void LoadBinary(NiStream& stream) override;
    const NiRTTI* GetRTTI() const override;
    NiBlendInterpolator* GetBlendInterpolator(unsigned short index, bool managerControlled,
                                             bool accumulateAnimations, float threshold, unsigned char size) override;

protected:
    bool ControlsTransform(NiInterpolator* interpolator, unsigned short index) const override;

public:
    int* __fastcall InitTimeController();

    static const NiRTTI ms_kRTTI;

    int m_iFloatsExtraDataIndex;
    NiFixedString m_kCtlrID;
};
