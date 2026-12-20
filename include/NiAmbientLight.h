#pragma once

#include "NiLight.h"

// 010a12cc: no additional fields beyond NiLight on PC.
class NiAmbientLight : public NiLight
{
  public:
    NiAmbientLight();
    static NiObject* __cdecl CreateObject();
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& process) override;
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
};
