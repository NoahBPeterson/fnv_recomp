#pragma once

#include "NiSingleInterpController.h"

// pdb: class NiTransformController, size 0x38, bases: NiSingleInterpController, 0 members
class NiTransformController : public NiSingleInterpController
{
public:
    bool IsTransformController() const override { return true; }
    NiTransformController();
    ~NiTransformController() override;
    static NiObject* __cdecl CreateObject();

    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& process) override;
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    void Update(NiUpdateData& update) override;
    NiInterpolator* GetInterpolatorAtIndex(unsigned short index) override;
    void SetInterpolatorForTarget(NiInterpolator* interpolator, unsigned short index) override;
    NiBlendInterpolator* GetBlendInterpolator(unsigned short index, bool managerControlled,
                                                     bool accumulateAnimations, float threshold, unsigned char size) override;
    bool TargetIsRequired(NiObjectNET* target) const override;
    bool ControlsTransform(NiInterpolator* interpolator, unsigned short index) const override;
};
