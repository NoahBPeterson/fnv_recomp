#pragma once

#include <stddef.h>
#include "NiSwitchNode.h"

class NiLODData;

// PC 0x010a0b64. The switch base owns the child array and the selected index.
class NiLODNode : public NiSwitchNode
{
  public:
    static const NiRTTI ms_RTTI;
    static int ms_iGlobalLOD;
    static NiObject* __cdecl CreateObject();

    NiLODNode();
    ~NiLODNode() override;
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& process) override;
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    void UpdateWorldData(NiUpdateData& data) override;
    void OnVisible(NiCullingProcess& culler) override;

    void UpdateChildrenWorldData();
    void SetLODData(NiLODData* data);
    void CopyLODMembers(NiLODNode* destination, CloningProcess& process);

    NiPointer<NiLODData> m_spLODData;
    bool m_bLODActive;
};

#if defined(_M_IX86)
static_assert(offsetof(NiLODNode, m_spLODData) == 0xcc);
static_assert(offsetof(NiLODNode, m_bLODActive) == 0xd0);
static_assert(sizeof(NiLODNode) == 0xd4);
#endif
