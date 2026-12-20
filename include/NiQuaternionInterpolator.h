#pragma once

#include "NiKeyBasedInterpolator.h"
#include "NiPointer.h"
#include "NiQuaternion.h"

class NiRotData;
class TimedRotationKey;

// pdb: class NiQuaternionInterpolator, size 0x24, bases: NiKeyBasedInterpolator, 3 members
class NiQuaternionInterpolator : public NiKeyBasedInterpolator
{
  public:
    NiQuaternionInterpolator();
    virtual ~NiQuaternionInterpolator();

    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    virtual NiObject* MakeClone(CloningProcess& arCloning);
    virtual void LoadBinary(NiStream& arStream);
    virtual void LinkObject(NiStream& arStream);
    virtual bool RegisterStreamables(NiStream& arStream);
    void SaveBinary(NiStream& arStream) override;
    virtual bool IsEqual(NiObject* apObject) const;
    virtual void GetViewerStrings(NiViewerStringsArray* pkStrings);
    virtual bool UpdateQuaternion(float afTime, NiObjectNET* apTarget, NiQuaternion& arValue);
    virtual bool IsQuaternionValueSupported() const;
    virtual void Collapse();
    virtual void GetInterpolatorTimeRange(float& arBeginKeyTime, float& arEndKeyTime) const;
    virtual void SetActiveTimeRange(float afStartTime, float afEndTime);
    virtual NiInterpolator* CloneForTimeRange(float afStartTime, float afEndTime);
    unsigned short GetKeyChannelCount() const override;
    unsigned int GetColorKeyCount(unsigned short usChannel) const override;
    NiAnimationKey::KeyType GetKeyType(unsigned short usChannel) const override;
    NiAnimationKey::KeyContent GetKeyContent(unsigned short usChannel) const override;
    NiAnimationKey* GetChannelKeys(unsigned short usChannel) const override;
    unsigned char GetColorKeySize(unsigned short usChannel) const override;
    bool GetChannelPosed(unsigned short usChannel) const override;

    void GuaranteeTimeRange_00a48960(float m_fStartTime, float m_fMaximumDistance);
    bool TimeHasChanged(float fTime);
    TimedRotationKey* GetKeys(unsigned int& uiNumKeys, int& eType, unsigned char& ucSize) const;
    bool GetQuaternionAtTime(float fTime, NiObjectNET* pkInterpTarget, NiQuaternion& kValue);
    void CollapseQuatInterp();

    NiQuaternion m_kQuaternionValue;
    NiPointer<NiRotData> m_spQuaternionData;
    unsigned int m_uiLastIdx; // src: XBOX_RETAIL_PDB +0x20 (old: m_uiLastKeyIndex)
};
