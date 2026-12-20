#pragma once

#include "NiPointLight.h"
#include "NiPoint3.h"

// pdb: class NiSpotLight, size 0x150 (here 0x114), bases: NiPointLight, 4 members
class NiSpotLight : public NiPointLight
{
  public:
    const NiRTTI* GetRTTI() const override;
    void CopyMemberData(NiSpotLight* dest, CloningProcess& process);
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    NiPoint3 m_kWorldDir;
    float m_f0108;
    float m_f010c;
    float m_f0110;
};

#if defined(_M_IX86)
static_assert(sizeof(NiSpotLight) == 0x114 && offsetof(NiSpotLight, m_kWorldDir) == 0xfc &&
              offsetof(NiSpotLight, m_f0108) == 0x108 && offsetof(NiSpotLight, m_f010c) == 0x10c &&
              offsetof(NiSpotLight, m_f0110) == 0x110, "PC spot-light layout");
#endif
