#pragma once

#include "NiInterpController.h"

class TreadEntry;

// pdb: class BSMultiTargetTreadTransfController, size 0x44 (here 0x38), bases: NiInterpController, 4 members
class BSMultiTargetTreadTransfController : public NiInterpController
{
public:
    bool TargetIsRequiredType() const override { return HasAVObjectTarget(); }
    const NiRTTI* GetRTTI() const override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    virtual NiInterpolator* GetInterpolator(unsigned short index) const;

    TreadEntry* entries;
};
