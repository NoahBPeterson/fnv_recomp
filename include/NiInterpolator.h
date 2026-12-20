#pragma once

#include "NiObject.h"

class NiObjectNET;
class NiAVObject;
class NiAVObjectPalette;
class NiQuatTransform;
class NiColorA;
class NiPoint3;
class NiQuaternion;
class NiBoolInterpolator;

// pdb: class NiInterpolator, size 0xc, bases: NiObject, 1 members
class NiInterpolator : public NiObject
{
  public:
    // PC read-only animation sentinels at 011A9424 and 011A9430.
    static const NiPoint3 INVALID_POINT3;
    static const NiColorA INVALID_COLOR;
    static const unsigned char INVALID_BOOL; // PC 0109A914: 2 means unposed
    static const float INVALID_FLOAT; // PC 0109A918: -FLT_MAX
    static const NiQuaternion INVALID_QUATERNION; // PC 011F4208, initialized by 00FB5530

    NiInterpolator();
    virtual ~NiInterpolator();

    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    void LoadBinary(NiStream& arStream) override;

    virtual bool UpdateTransform(float afTime, NiObjectNET* apTarget, NiQuatTransform& arValue);
    virtual bool UpdateColorA(float afTime, NiObjectNET* apTarget, NiColorA& arValue);
    virtual bool UpdatePoint3(float afTime, NiObjectNET* apTarget, NiPoint3& arValue);
    virtual bool UpdateQuaternion(float afTime, NiObjectNET* apTarget, NiQuaternion& arValue);
    virtual bool UpdateFloat(float afTime, NiObjectNET* apTarget, float& arValue);
    virtual bool UpdateBool(float afTime, NiObjectNET* apTarget, bool& arValue);
    virtual bool IsBoolValueSupported() const;
    virtual bool IsFloatValueSupported() const;
    virtual bool IsQuaternionValueSupported() const;
    virtual bool IsPoint3ValueSupported() const;
    virtual bool IsColorAValueSupported() const;
    virtual bool IsTransformValueSupported() const;
    virtual void Collapse();
    virtual void GetInterpolatorTimeRange(float& arBeginKeyTime, float& arEndKeyTime) const;
    virtual void SetActiveTimeRange(float afStartTime, float afEndTime);
    virtual NiInterpolator* CloneForTimeRange(float fStartTime, float fEndTime);
    virtual bool ResolveTargetObject(NiAVObjectPalette* pkPalette);
    virtual bool SetUpDependencies();
    virtual bool AlwaysUpdate() const;
    virtual NiBoolInterpolator* IsNiBoolInterpolator() const;

    void IncRefCount();
    void DecRefCount();
    bool Update(float afTime, NiObjectNET* apTarget, NiQuatTransform& arValue);
    bool Update(float afTime, NiObjectNET* apTarget, NiColorA& arValue);
    bool Update(float afTime, NiObjectNET* apTarget, NiPoint3& arValue);
    bool Update(float afTime, NiObjectNET* apTarget, float& arValue);
    bool Update(float afTime, NiObjectNET* apTarget, const void* apUpdateData);
    bool Update(float afTime, NiAVObject* apTarget, const NiQuatTransform& arValue);

    float m_fLastTime;
};
