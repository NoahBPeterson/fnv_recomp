#pragma once

#include "BSMultiBoundShape.h"

class BSMultiBoundCapsule : public BSMultiBoundShape
{
public:
    BSMultiBoundCapsule();
    const NiRTTI* GetRTTI() const override;
    int GetShapeType() override { return 4; }
    float GetRadius() const override { return Radius; }
    NiObject* MakeClone(CloningProcess&) override;
    void LoadBinary(NiStream&) override;
    void SaveBinary(NiStream&) override;

    NiPoint3 PointA; // PC +0xc
    NiPoint3 PointB; // PC +0x18
    float Radius;    // PC +0x24
};
