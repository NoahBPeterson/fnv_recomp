#pragma once

#include "NiLight.h"
#include "NiPoint3.h"

// pdb: class NiDirectionalLight, size 0x130 (here 0xfc), bases: NiLight, 1 members
class NiDirectionalLight : public NiLight
{
  public:
    NiDirectionalLight();
    const NiRTTI* GetRTTI() const override;
    static NiObject* __cdecl CreateObject();
    NiObject* MakeClone(CloningProcess& process) override;
    void UpdateWorldData(NiUpdateData& update) override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    void SetAmbientColor(const NiColor& color);
    void SetDiffuseColor(const NiColor& color);

    NiPoint3 m_kWorldDir;
};

#if defined(_M_IX86)
static_assert(offsetof(NiDirectionalLight, m_kWorldDir) == 0xf0 && sizeof(NiDirectionalLight) == 0xfc,
              "PC NiDirectionalLight::UpdateWorldData stores one vector at +0xf0");
#endif
