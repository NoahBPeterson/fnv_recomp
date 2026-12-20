#pragma once

#include "NiKeyBasedInterpolator.h"
#include "NiAVObject.h"
#include "NiQuatTransform.h"
#include "NiPoint3.h"
#include "NiAnimationKey.h"

class PositionKeyInterpolator;
class TimedRotationKey;
class TimedAnimationKey;
class NiTransformData;

// pdb: class NiTransformInterpolator, size 0x48, bases: NiKeyBasedInterpolator, 7 members
class NiTransformInterpolator : public NiKeyBasedInterpolator
{
  public:
    NiTransformInterpolator(NiQuatTransform) throw();
    NiTransformInterpolator(NiTransformData*);
    ~NiTransformInterpolator() override;
    NiTransformInterpolator& operator=(const NiTransformInterpolator&);

    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess&) override;
    void LoadBinary(NiStream&) override;
    void LinkObject(NiStream&) override;
    bool RegisterStreamables(NiStream&) override;
    void SaveBinary(NiStream&) override;
    bool IsEqual(NiObject*) const override;
    void GetViewerStrings(NiViewerStringsArray*) override;
    bool UpdateTransform(float, NiObjectNET*, NiQuatTransform&) override;
    bool IsTransformValueSupported() const override;
    void Collapse() override;
    void GetInterpolatorTimeRange(float&, float&) const override;
    void SetActiveTimeRange(float, float) override;
    NiInterpolator* CloneForTimeRange(float, float) override;
    unsigned short GetKeyChannelCount() const override;
    unsigned int GetColorKeyCount(unsigned short usChannel) const override;
    NiAnimationKey::KeyType GetKeyType(unsigned short usChannel) const override;
    NiAnimationKey::KeyContent GetKeyContent(unsigned short usChannel) const override;
    NiAnimationKey* GetChannelKeys(unsigned short usChannel) const override;
    unsigned char GetColorKeySize(unsigned short usChannel) const override;
    bool GetChannelPosed(unsigned short usChannel) const override;

    PositionKeyInterpolator* GetPosData(unsigned int&, NiAnimationKey::KeyType&, unsigned char&) const;
    TimedRotationKey* GetRotData(unsigned int&, NiAnimationKey::KeyType&, unsigned char&) const;
    TimedAnimationKey* GetScaleData(unsigned int&, NiAnimationKey::KeyType&, unsigned char&) const;
    void SetTransformData(NiTransformData*);
    void SetPoseValue(NiQuatTransform pose);

    void CopyMembers(NiTransformInterpolator*, CloningProcess&);
    void CopyMemberData(int);

    NiQuatTransform m_kTransformValue; // src: XBOX_RETAIL_PDB +0xc (old: m_kDefaultTransform)
    NiPointer<NiTransformData> m_spData; // src: XBOX_RETAIL_PDB +0x2c (old: m_spTransformData)
    unsigned short m_usLastTransIdx; // src: XBOX_RETAIL_PDB +0x30 (old: m_usLastRotationKeyIndex)
    unsigned short m_usLastRotIdx; // src: XBOX_RETAIL_PDB +0x32 (old: m_usLastPositionKeyIndex)
    unsigned short m_usLastScaleIdx; // src: XBOX_RETAIL_PDB +0x34 (old: m_usLastScaleKeyIndex)
    unsigned char layoutPadding36[2];
    NiPoint3 m_origTranslate; // src: XBOX_RETAIL_PDB +0x38 (old: m_kDefaultTranslation)
    bool bPose; // src: XBOX_RETAIL_PDB +0x44 (old: m_bPoseValid)
    unsigned char layoutPadding45[3];
};
