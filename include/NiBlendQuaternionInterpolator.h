#pragma once

#include "NiBlendInterpolator.h"
#include "NiQuaternion.h"

class StrArr;

// pdb: class NiBlendQuaternionInterpolator, size 0x40, bases: NiBlendInterpolator, 1 members
class NiBlendQuaternionInterpolator : public NiBlendInterpolator
{
public:
    virtual NiObject* MakeClone(CloningProcess& cloning);
    virtual void LoadBinary(NiStream& stream);
    virtual void SaveBinary(NiStream& stream);
    virtual bool IsEqual(NiObject* object) const;
    virtual void GetViewerStrings(NiViewerStringsArray* strings);
    virtual bool UpdateQuaternion(float time, NiObjectNET* target, NiQuaternion& value);
    bool IsQuaternionValueSupported() const override { return true; }
    bool InterpolatorIsCorrectType(NiInterpolator* interpolator) override;

    bool Interpolate(float time, void* target, NiQuaternion* value);
    void AppendInterpolatorStrings(StrArr* strings);
    unsigned char CheckWithOffset(void* object);
    bool UpdateSingle(float time, NiObjectNET* target, NiQuaternion& value);
    bool BlendValues(float time, void* pkInterpTarget, NiQuaternion& value);

    NiQuaternion m_kQuaternionValue;
};
