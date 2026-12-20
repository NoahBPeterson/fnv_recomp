#pragma once

#include "NiKeyBasedInterpolator.h"
#include "NiPoint3.h"

class NiPosData;
class StateNode;
class ImageSpaceModifierInstanceDOF;
class TESBoundObject;
class ExtraDataList;

// pdb: class NiPoint3Interpolator, size 0x20 (here 0x48), bases: NiKeyBasedInterpolator, 3 members
class NiPoint3Interpolator : public NiKeyBasedInterpolator
{
  public:
    NiPoint3Interpolator() throw();
    NiPoint3Interpolator(NiPosData* pkPosData);
    NiPoint3Interpolator(NiPoint3 kPoseValue) throw();
    virtual ~NiPoint3Interpolator();
    NiPoint3Interpolator& operator=(const NiPoint3Interpolator&);

    virtual const NiRTTI* GetRTTI() const;
    virtual NiObject* MakeClone(CloningProcess& arCloning);
    virtual void LoadBinary(NiStream& arStream);
    virtual bool RegisterStreamables(NiStream& arStream);
    virtual void SaveBinary(NiStream& arStream);
    virtual bool IsEqual(NiObject* pkObject) const;
    virtual void GetViewerStrings(NiViewerStringsArray* pkStrings);
    virtual bool UpdatePoint3(float time, NiObjectNET* target, NiPoint3& value);
    virtual bool IsPoint3ValueSupported() const;
    virtual void Collapse();
    virtual void SetActiveTimeRange(float afStartTime, float afEndTime);
    virtual NiInterpolator* CloneForTimeRange(float afStartTime, float afEndTime);

    unsigned short GetKeyChannelCount() const override;
    unsigned int GetColorKeyCount(unsigned short usChannel) const override;
    NiAnimationKey::KeyType GetKeyType(unsigned short usChannel) const override;
    NiAnimationKey::KeyContent GetKeyContent(unsigned short usChannel) const override;
    NiAnimationKey* GetChannelKeys(unsigned short usChannel) const override;
    unsigned char GetColorKeySize(unsigned short usChannel) const override;
    bool GetChannelPosed(unsigned short usChannel) const override;

    bool Update(float fTime, NiObjectNET* pkInterpTarget, NiPoint3& kValue);
    void CreateObject(int mode, bool force);
    void CopyMemberData(NiPoint3Interpolator* pkDest, CloningProcess& kCloning);
    void CopyMemberData(NiPoint3Interpolator* pkDest, void* pvCloning);
    void CloneTo(NiPoint3Interpolator* pkDest, CloningProcess& kCloning);
    NiPoint3Interpolator* CreateClone_00a49b30(void* kCloning);
    NiPoint3Interpolator* CreateRangeInterpolator(float fStartTime, float fEndTime);
    void CollapseConstantPosData();
    void SetPoseValue(NiPoint3 kPoseValue);

    union
    {
        struct
        {
            NiPoint3 m_kValue;
            NiPosData* m_spPosData;
            unsigned int m_uiLastKeyIndex;
        };
        struct
        {
            void* state0c;
            StateNode* state10;
            float state14;
            float state18;
            int state1c;
            int state20;
            int state24;
            ImageSpaceModifierInstanceDOF* state28;
            ImageSpaceModifierInstanceDOF* state2c;
            int state30;
            int state34;
            bool state38;
            char pad39[3];
            int state3c;
            TESBoundObject* state40;
            ExtraDataList* state44;
        };
    };
};
