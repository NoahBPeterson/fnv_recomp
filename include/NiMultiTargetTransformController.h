#pragma once

#include "NiInterpController.h"
#include "NiBlendTransformInterpolator.h"

// pdb: class NiMultiTargetTransformController, size 0x40, bases: NiInterpController, 3 members
class NiMultiTargetTransformController : public NiInterpController
{
public:
    static NiObject* __cdecl CreateObject();
    bool TargetIsRequiredType() const override;
    NiMultiTargetTransformController();
    explicit NiMultiTargetTransformController(unsigned short n);
    ~NiMultiTargetTransformController() override;

    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& process) override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    void ProcessClone(CloningProcess& process) override;
    void Update(NiUpdateData& update) override;

    unsigned short GetTargetCount() const override;
    const char* GetTargetName(unsigned short index) const override;
    unsigned short GetTargetIndex(const char* id) const override;
    unsigned short GetTargetIndex(const NiFixedString& id) const override;
    NiInterpolator* GetInterpolator(unsigned short index) const override;
    void SetInterpolator(NiInterpolator* interpolator, unsigned short index) override;
    void AdvanceControllerTime() override;
    NiInterpolator* GetInterpolatorAtIndex(unsigned short usIndex) override;
    void SetInterpolatorForTarget(NiInterpolator* interpolator, unsigned short index) override;
    NiBlendInterpolator* GetBlendInterpolator(unsigned short index, bool managerControlled,
                                              bool accumulateAnimations, float threshold, unsigned char size) override;
    void SetActiveTimeRange(float startTime, float endTime) override;
    bool ControlsTransform(NiInterpolator* interpolator, unsigned short index) const override;

    void UpdateInterpolatorsAtTime(float time, bool selective);
    unsigned short GetNumTargets() const;
    NiBlendTransformInterpolator* GetBlendInterpolator(unsigned short usIndex);
    NiAVObject* GetTarget(unsigned short index) const;
    unsigned short FindTarget(NiAVObject* target) const;
    unsigned short AddTarget(NiAVObject* target);
    unsigned short FindIndexByValue(NiAVObject* target);
    void SetInterpolatorTarget(unsigned short index, NiAVObject* target);
    void CopyMemberData(NiMultiTargetTransformController* clone, CloningProcess& process);
    void AllocateStorage(unsigned short usCount);
    void ClearInterpolators();

    NiBlendTransformInterpolator* m_pkBlendInterpolators;
    NiAVObject** m_ppTargetObjects;
    unsigned short m_usNumInterps;
    unsigned char unk3E[2];
};

static_assert(sizeof(void*) != 4 || (sizeof(NiMultiTargetTransformController) == 0x40 &&
              offsetof(NiMultiTargetTransformController, m_pkBlendInterpolators) == 0x34 &&
              offsetof(NiMultiTargetTransformController, m_ppTargetObjects) == 0x38 &&
              offsetof(NiMultiTargetTransformController, m_usNumInterps) == 0x3c));
