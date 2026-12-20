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

    int m_iFloatsExtraDataIndex;
    NiFixedString m_kCtlrID;
};
