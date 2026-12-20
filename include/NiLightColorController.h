#pragma once

#include "NiPoint3InterpController.h"

// pdb: class NiLightColorController, size 0x3c (here 0x38), bases: NiPoint3InterpController, 1 members
class NiLightColorController : public NiPoint3InterpController
{
public:
    void LinkObject(NiStream& stream) override;
};
