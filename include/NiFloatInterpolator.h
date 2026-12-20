#pragma once

#include "NiKeyBasedInterpolator.h"
#include "NiAVObject.h"
#include "NiFloatData.h"

// pdb: class NiFloatInterpolator, size 0x18, bases: NiKeyBasedInterpolator, 3 members
class NiFloatInterpolator : public NiKeyBasedInterpolator
{
  public:
    static NiObject* __cdecl CreateObject();
    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    NiFloatInterpolator();
    NiFloatInterpolator(NiFloatData* pkFloatData);
    virtual ~NiFloatInterpolator();
    NiFloatInterpolator& operator=(const NiFloatInterpolator&);

    NiObject* MakeClone(CloningProcess& cloning) override;
    void CopyMembers(NiFloatInterpolator* dest, CloningProcess& cloning);
    void LoadBinary(NiStream& kStream) override;
    bool RegisterStreamables(NiStream& kStream) override;
    void SaveBinary(NiStream& kStream) override;
    bool IsFloatValueSupported() const override;
    virtual bool UpdateFloat(float time, NiObjectNET* target, float& result);
    virtual void Collapse();

    unsigned short GetKeyChannelCount() const override;
    unsigned int GetColorKeyCount(unsigned short usChannel) const override;
    NiAnimationKey::KeyType GetKeyType(unsigned short usChannel) const override;
    NiAnimationKey::KeyContent GetKeyContent(unsigned short usChannel) const override;
    NiAnimationKey* GetChannelKeys(unsigned short usChannel) const override;
    unsigned char GetColorKeySize(unsigned short usChannel) const override;
    bool GetChannelPosed(unsigned short usChannel) const override;

    void IncRefCount();
    void DecRefCount();
    bool Update(float time, NiObjectNET* target, float& result);
    NiFloatInterpolator* FUN_00a3c390(float value);
    void SetFloatValue(float value);
    void SetKeys(TimedAnimationKey* keys, unsigned count, NiAnimationKey::KeyType type);
    void FUN_007fc2b0(NiFloatData* data);
    void SetKeyData(void* pkKeys, unsigned int uiNumKeys, unsigned int eType);
    void SetAnimationKeys(TimedAnimationKey* pkKeys, unsigned int uiNumKeys, NiAnimationKey::KeyType eType);
    void SetAnimationKeys(void* keys, unsigned int count, unsigned int type);

    float m_fFloatValue; // src: XBOX_RETAIL_PDB +0xc (old: value)
    NiPointer<NiFloatData> m_spFloatData; // src: XBOX_RETAIL_PDB +0x10 (old: data)
    unsigned int m_uiLastIdx; // src: XBOX_RETAIL_PDB +0x14 (old: lastIndex)
};
