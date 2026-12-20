#pragma once

#include "NiObject.h"

class NiBSplineBasisData;

// pdb: class NiBSplineData, size 0x18, bases: NiObject, 4 members
class NiBSplineData : public NiObject
{
  public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    ~NiBSplineData() override;
    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    void CalculateSplineValue(float, float*, unsigned int, NiBSplineBasisData*, unsigned int);
    void CalculateSplineValue(float, float*, unsigned int, NiBSplineBasisData*, unsigned int, float, float);

    float* m_pafControlPoints = nullptr;
    short* m_pasCompactControlPoints = nullptr;
    unsigned int m_uiControlPointCount = 0;
    unsigned int m_uiCompactControlPointCount = 0;
};
