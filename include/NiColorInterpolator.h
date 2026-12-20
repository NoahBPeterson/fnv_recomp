#pragma once

#include "NiKeyBasedInterpolator.h"
#include "NiAVObject.h"
#include "NiColorA.h"

class NiColorData;
class ColorAnimationKey;

#include "NiAnimationKey.h"

// pdb: class NiColorInterpolator, size 0x24, bases: NiKeyBasedInterpolator, 3 members
class NiColorInterpolator : public NiKeyBasedInterpolator
{
  public:
    NiColorInterpolator(NiColorData* pkColorData = 0) throw();
    virtual ~NiColorInterpolator();
    NiColorInterpolator& operator=(const NiColorInterpolator&);

    virtual const NiRTTI* GetRTTI() const;
    virtual NiObject* MakeClone(CloningProcess&);
    virtual void LoadBinary(NiStream&);
    virtual void LinkObject(NiStream&);
    virtual bool RegisterStreamables(NiStream&);
    virtual void SaveBinary(NiStream&);
    virtual bool IsEqual(NiObject*) const;
    virtual void GetViewerStrings(NiViewerStringsArray*);
    virtual bool UpdateColorA(float, NiObjectNET*, NiColorA&);
    virtual bool IsColorAValueSupported() const;
    virtual void Collapse();
    virtual void SetActiveTimeRange(float, float);
    virtual NiInterpolator* CloneForTimeRange(float, float);
    unsigned short GetKeyChannelCount() const override;
    unsigned int GetColorKeyCount(unsigned short usChannel) const override;
    NiAnimationKey::KeyType GetKeyType(unsigned short usChannel) const override;
    NiAnimationKey::KeyContent GetKeyContent(unsigned short usChannel) const override;
    NiAnimationKey* GetChannelKeys(unsigned short usChannel) const override;
    unsigned char GetColorKeySize(unsigned short usChannel) const override;
    bool GetChannelPosed(unsigned short usChannel) const override;

    bool Update(float, NiObjectNET*, NiColorA&);
    NiColorData* GetColorData() const;
    void SetColorData(NiColorData*);
    void SetColorValue(NiColorA);
    void ReplaceKeys(ColorAnimationKey*, unsigned int, NiAnimationKey::KeyType);


    NiColorA m_kColorValue;
    NiPointer<NiColorData> m_spColorData;
    unsigned int m_uiLastIdx; // src: XBOX_RETAIL_PDB +0x20 (old: m_uiLastKeyIndex)
};
