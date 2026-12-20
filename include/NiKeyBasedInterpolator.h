#pragma once

#include "NiInterpolator.h"

class NiAnimationKey;

// pdb: class NiKeyBasedInterpolator, size 0xc, bases: NiInterpolator, 0 members
class NiKeyBasedInterpolator : public NiInterpolator
{
  public:
    NiKeyBasedInterpolator() throw();
    virtual ~NiKeyBasedInterpolator();
    NiKeyBasedInterpolator& operator=(const NiKeyBasedInterpolator&);

    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    void LoadBinary(NiStream& kStream) override;
    virtual void GetInterpolatorTimeRange(float& arBeginKeyTime, float& arEndKeyTime) const;

    virtual unsigned short GetKeyChannelCount() const = 0;
    virtual unsigned int GetColorKeyCount(unsigned short usChannel) const = 0;
    virtual void vf57() = 0;
    virtual void vf58() = 0;
    virtual NiAnimationKey* GetChannelKeys(unsigned short usChannel) const = 0;
    virtual unsigned char GetColorKeySize(unsigned short usChannel) const = 0;
    virtual void vf61(unsigned short usChannel) = 0;
};
