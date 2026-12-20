#pragma once
#include "NiPointer.h"

#include "NiKeyBasedInterpolator.h"

class NiBoolData;

// pdb: class NiBoolInterpolator, size 0x18, bases: NiKeyBasedInterpolator, 3 members
class NiBoolInterpolator : public NiKeyBasedInterpolator
{
  public:
    static NiObject* __cdecl CreateObject();
    NiBoolInterpolator() throw();
    NiBoolInterpolator(bool abValue) throw();
    explicit NiBoolInterpolator(NiBoolData* pkBoolData) throw();
    virtual ~NiBoolInterpolator() throw();

    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    virtual NiObject* MakeClone(CloningProcess& kCloning);
    virtual void LoadBinary(NiStream& arStream);
    virtual void LinkObject(NiStream& arStream);
    virtual bool RegisterStreamables(NiStream& arStream);
    virtual void SaveBinary(NiStream& arStream);
    virtual bool IsEqual(NiObject* pkObject) const;
    virtual void GetViewerStrings(NiViewerStringsArray* pkStrings);
    virtual bool UpdateBool(float fTime, NiObjectNET* pkInterpTarget, bool& bValue);
    virtual bool IsBoolValueSupported() const;
    virtual void Collapse();
    virtual void SetActiveTimeRange(float afStartTime, float afEndTime);
    virtual NiInterpolator* CloneForTimeRange(float fStartTime, float fEndTime);
    virtual NiBoolInterpolator* IsNiBoolInterpolator() const;
    unsigned short GetKeyChannelCount() const override;
    unsigned int GetColorKeyCount(unsigned short usChannel) const override;
    NiAnimationKey::KeyType GetKeyType(unsigned short usChannel) const override;
    NiAnimationKey::KeyContent GetKeyContent(unsigned short usChannel) const override;
    NiAnimationKey* GetChannelKeys(unsigned short usChannel) const override;
    unsigned char GetColorKeySize(unsigned short usChannel) const override;
    bool GetChannelPosed(unsigned short usChannel) const override;

    void SetAnimationKeys(void* keys, unsigned int keyType, unsigned int count);
    void CopyMembers(NiBoolInterpolator*, CloningProcess&);
    void SetPoseValue(bool);
    // The third state (INVALID_BOOL) must survive save, load and pose checks.
    unsigned char m_bBoolValue;
    unsigned char unk0D[3];
    NiPointer<NiBoolData> m_spBoolData;
    unsigned int m_uiLastIdx; // src: XBOX_RETAIL_PDB +0x14 (old: m_uiLastKeyIndex)
};
