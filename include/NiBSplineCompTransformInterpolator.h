#pragma once

#include "NiBSplineTransformInterpolator.h"
#include <cstddef>

// pdb: class NiBSplineCompTransformInterpolator, size 0x60, bases: NiBSplineTransformInterpolator, 1 members
class NiBSplineCompTransformInterpolator : public NiBSplineTransformInterpolator
{
public:
    NiBSplineCompTransformInterpolator();

    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    bool UpdateTransform(float time, NiObjectNET* target, NiQuatTransform& value) override;
    bool IsCompressed() const override;

    float m_afCompScalars[6]; // src: XBOX_RETAIL_PDB +0x48 (old: m_afOffsetAndHalfRange)
};

#if defined(_M_IX86)
static_assert(sizeof(NiBSplineCompTransformInterpolator) == 0x60 &&
              offsetof(NiBSplineCompTransformInterpolator, m_afCompScalars) == 0x48,
              "NiBSplineCompTransformInterpolator Win32 layout");
#endif
