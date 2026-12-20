#pragma once

#include "NiGeometry.h"

// pdb: class NiParticles, size 0xf0 (here 0xc4), bases: NiGeometry, 0 members
class NiParticles : public NiGeometry
{
  public:
    NiParticles();
    virtual ~NiParticles();
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    virtual void CalculateConsistency(bool bTool);
};
