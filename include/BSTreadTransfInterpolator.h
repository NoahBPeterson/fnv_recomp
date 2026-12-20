#pragma once

#include "NiKeyBasedInterpolator.h"
#include "NiAVObject.h"

class TreadTransformEntry;

// pdb: class BSTreadTransfInterpolator, size 0x24, bases: NiKeyBasedInterpolator, 6 members
class BSTreadTransfInterpolator : public NiKeyBasedInterpolator
{
  public:
    BSTreadTransfInterpolator() throw();
    virtual ~BSTreadTransfInterpolator();

    virtual const NiRTTI* GetRTTI() const;
    virtual NiObject* MakeClone(CloningProcess& arCloning);
    virtual void LoadBinary(NiStream& arStream);
    virtual void LinkObject(NiStream& arStream);
    virtual void SaveBinary(NiStream& arStream);
    virtual bool IsEqual(NiObject* apObject) const;
    virtual bool UpdateTransform(float afTime, NiObjectNET* apTarget, NiQuatTransform& arValue);

    unsigned short GetKeyChannelCount() const override;
    unsigned int GetColorKeyCount(unsigned short usChannel) const override;
    NiAnimationKey::KeyType GetKeyType(unsigned short usChannel) const override;
    NiAnimationKey::KeyContent GetKeyContent(unsigned short usChannel) const override;
    NiAnimationKey* GetChannelKeys(unsigned short usChannel) const override;
    unsigned char GetColorKeySize(unsigned short usChannel) const override;
    bool GetChannelPosed(unsigned short usChannel) const override;

    void CopyMembers(BSTreadTransfInterpolator* pkDest, void* kCloning);
    BSTreadTransfInterpolator* CreateClone_00a439e0(void* kCloning);
    void FUN_00a43690(BSTreadTransfInterpolator* pkDest, void* kCloning);
    void* FUN_00a43a50(unsigned int flags);

    TreadTransformEntry* Links; // src: XBOX_RETAIL_PDB +0xc (old: entries)
    unsigned int uiNumLinks; // src: XBOX_RETAIL_PDB +0x10 (old: count)
    float fCurrLerp; // src: XBOX_RETAIL_PDB +0x14 (old: firstValue)
    float fDiffLerp; // src: XBOX_RETAIL_PDB +0x18 (old: secondValue)
    unsigned int uiLastLerpIdx; // src: XBOX_RETAIL_PDB +0x1c (old: unk1c)
    NiPointer<NiObject> spLerpData; // src: XBOX_RETAIL_PDB +0x20 (old: reference)
};
