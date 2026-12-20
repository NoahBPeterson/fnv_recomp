#pragma once

#include "NiBlendInterpolator.h"

// pdb: class BSBlendTreadTransfInterpolator, size 0x34, bases: NiBlendInterpolator, 1 members
class BSBlendTreadTransfInterpolator : public NiBlendInterpolator
{
  public:
    bool InterpolatorIsCorrectType(NiInterpolator* interpolator) override;
    void LoadBinary(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    virtual bool UpdateTransform(float, NiObjectNET*, NiQuatTransform&);
    virtual NiObject* MakeClone(CloningProcess&);
    bool IsEqual(NiObject* object) const override;

    bool Update(float, NiObjectNET*, NiQuatTransform&);
    bool UpdateSingleInterpolator(float, NiObjectNET*, NiQuatTransform&);
    bool UpdateAccumulatedTransform(float, NiObjectNET*, NiQuatTransform&);

    float fCurrLerp; // src: XBOX_RETAIL_PDB +0x30 (old: m_fPhase)
};
