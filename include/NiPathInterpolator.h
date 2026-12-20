#pragma once

#include "NiKeyBasedInterpolator.h"
#include "NiQuaternion.h"
#include "NiPoint3.h"

class NiPosData;
class NiFloatData;
class PositionKeyInterpolator;
class NiMatrix3;
class StrArr;

// pdb: class NiPathInterpolator, size 0x5c, bases: NiKeyBasedInterpolator, 15 members
class NiPathInterpolator : public NiKeyBasedInterpolator
{
  public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    NiPathInterpolator(NiPosData* pkPathData = 0, NiFloatData* pkPctData = 0);
    virtual ~NiPathInterpolator();

    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& arCloning) override;
    void LoadBinary(NiStream& arStream) override;
    void LinkObject(NiStream& arStream) override;
    bool RegisterStreamables(NiStream& arStream) override;
    void SaveBinary(NiStream& arStream) override;
    bool IsEqual(NiObject* apObject) const override;
    void GetViewerStrings(NiViewerStringsArray* apStrings) override;
    void ProcessClone(CloningProcess& arCloning) override;
    bool UpdateTransform(float afTime, NiObjectNET* apTarget, NiQuatTransform& arValue) override;
    bool IsTransformValueSupported() const override;
    void GetInterpolatorTimeRange(float& begin, float& end) const override;
    void SetActiveTimeRange(float afStartTime, float afEndTime) override;
    virtual NiInterpolator* CloneForTimeRange(float fStartTime, float fEndTime);
    unsigned short GetKeyChannelCount() const override;
    unsigned int GetColorKeyCount(unsigned short usChannel) const override;
    NiAnimationKey::KeyType GetKeyType(unsigned short usChannel) const override;
    NiAnimationKey::KeyContent GetKeyContent(unsigned short usChannel) const override;
    NiAnimationKey* GetChannelKeys(unsigned short usChannel) const override;
    unsigned char GetColorKeySize(unsigned short usChannel) const override;
    bool GetChannelPosed(unsigned short usChannel) const override;

    NiPoint3 GenPathInterp(unsigned first, unsigned second, float time);
    void CopyMembers(NiPathInterpolator* dest, CloningProcess& cloning);
    PositionKeyInterpolator* GetPathKeys(unsigned int& count, unsigned int& type,
        unsigned char& stride) const;
    float CalcTotalLength();
    void SetConstantVelocityData();
    float PathLength(unsigned int first, unsigned int second, float time);
    float PathSpeed(unsigned int first, unsigned int second, float time);
    void GetPercentLoc(float fPercent, unsigned int& uiI1, unsigned int& uiI2, float& fNormTime);
    void FindKeyPair(float fTime, unsigned int& i1, unsigned int& i2, float& fNormTime);
    void CalcRefFrame(unsigned int ui1, unsigned int ui2, float fNormTime,
        NiMatrix3* kRefFrame);
    void SetBit(bool bVal, unsigned short uMask);
    bool GetBit(unsigned short uMask) const;
    unsigned short GetField(unsigned short uMask, unsigned short uPos) const;
    void SetConstVelocity(bool b);
    bool GetConstVelocity() const;
    bool GetCVDataNeedsUpdate() const;
    void SetCVDataNeedsUpdate(bool value);
    bool GetFollow() const;
    bool TimeHasChanged(float fTime) const;

    unsigned short m_uFlags; // src: XBOX_RETAIL_PDB +0xc (old: m_uiObjectFlags)
    unsigned short unk0E;
    union
    {
        unsigned int m_uiPathKeyCount;
        int unk10;
    };
    union
    {
        unsigned int m_uiPercentKeyCount;
        int unk14;
    };
    NiPosData* m_spPathData; // src: XBOX_RETAIL_PDB +0x18 (old: m_pPathObject)
    NiFloatData* m_spPctData; // src: XBOX_RETAIL_PDB +0x1c (old: m_pPathInterp)
    float* m_pfPartialLength; // src: XBOX_RETAIL_PDB +0x20 (old: m_pfPathLengths)
    float m_fTotalLength; // src: XBOX_RETAIL_PDB +0x24 (old: m_fTotalPathLength)
    float m_fMaxBankAngle; // src: XBOX_RETAIL_PDB +0x28 (old: m_fPreviousTime)
    float m_fSmoothing; // src: XBOX_RETAIL_PDB +0x2c (old: m_fLastPercent)
    short m_sFollowAxis; // src: XBOX_RETAIL_PDB +0x30 (old: m_sLastPathIndex)
    short unk32;
    union
    {
        float m_fPathLength;
        int unk34;
    };
    int m_eBankDir; // src: XBOX_RETAIL_PDB +0x38 (old: m_iPathPointCount)
    NiQuaternion m_kRotation; // src: XBOX_RETAIL_PDB +0x3c (old: m_kRotationMatrix)
    NiPoint3 m_kPosition; // src: XBOX_RETAIL_PDB +0x4c (old: m_kPathOffset)
    union
    {
        float m_fLast;
        float m_fZValue;
    };
};
