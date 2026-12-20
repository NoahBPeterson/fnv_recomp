#pragma once

#include "NiBlendInterpolator.h"
#include "NiQuatTransform.h"

class AccumItem;
class NiObjectNET;

// pdb: class NiBlendAccumTransformInterpolator, size 0x58, bases: NiBlendInterpolator, 3 members
class NiBlendAccumTransformInterpolator : public NiBlendInterpolator
{
public:
    NiBlendAccumTransformInterpolator();
    NiBlendAccumTransformInterpolator(bool managerControlled, float threshold, unsigned char arraySize);
    ~NiBlendAccumTransformInterpolator() override;

    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    static NiObject* __cdecl CreateObject();
    NiObject* MakeClone(CloningProcess& process) override;
    void CopyMembers(NiBlendAccumTransformInterpolator* dest, CloningProcess& process);
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    bool UpdateTransform(float time, NiObjectNET* target, NiQuatTransform& value) override;
    unsigned char AddInterpolatorItem(NiInterpolator* interpolator, float weight, char priority, float ease) override;
    void RemoveInterpolatorAt(unsigned char index) override;
    bool GrowInterpolatorArray() override;
    bool IsTransformValueSupported() const override { return true; }
    bool InterpolatorIsCorrectType(NiInterpolator* interpolator) override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    virtual bool vf59(NiQuatTransform* value);

    void ClearAccumulatedTransform();
    void CalculateSingleValue(float fTime, NiObjectNET* pkInterpTarget);
    bool StoreSingleValue(float fTime, NiObjectNET* pkInterpTarget, NiQuatTransform& kValue);

    NiQuatTransform m_kAccumulatedTransformValue; // src: XBOX_RETAIL_PDB +0x30 (old: m_kAccumulatedTransform)
    AccumItem* m_pkAccumArray; // src: XBOX_RETAIL_PDB +0x50 (old: m_pAccumulationData)
    bool m_bReset; // src: XBOX_RETAIL_PDB +0x54 (old: m_bHasAccumulation)
};
