#pragma once

#include "NiBlendInterpolator.h"

// pdb: class BSBlendTreadTransfInterpolator, size 0x34, bases: NiBlendInterpolator, 1 members
class BSBlendTreadTransfInterpolator : public NiBlendInterpolator
{
  public:
    BSBlendTreadTransfInterpolator() throw();
    ~BSBlendTreadTransfInterpolator() override;
    static NiObject* __cdecl CreateObject();
    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    bool InterpolatorIsCorrectType(NiInterpolator* interpolator) override;
    void LoadBinary(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool UpdateTransform(float, NiObjectNET*, NiQuatTransform&) override;
    NiObject* MakeClone(CloningProcess&) override;
    bool IsEqual(NiObject* object) const override;

    bool UpdateSingleInterpolator(float, NiObjectNET*, NiQuatTransform&);
    bool UpdateAccumulatedTransform(float, NiObjectNET*, NiQuatTransform&);

    float fCurrLerp; // src: XBOX_RETAIL_PDB +0x30 (old: m_fPhase)
};

static_assert(sizeof(void*) != 4 || (sizeof(BSBlendTreadTransfInterpolator) == 0x34 &&
    offsetof(BSBlendTreadTransfInterpolator, fCurrLerp) == 0x30));
