#pragma once

#include <stddef.h>
#include "NiNode.h"

// pdb: class NiSortAdjustNode, size 0xe0 (here 0xb0), bases: NiNode, 1 members
class NiSortAdjustNode : public NiNode
{
  public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    NiSortAdjustNode();
    NiSortAdjustNode(unsigned int uiChildCount);
    NiSortAdjustNode(int mode);
    ~NiSortAdjustNode() override;
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& process) override;
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    void OnVisible(NiCullingProcess& culler) override;
    bool IsEqual(NiObject* object) const override;
    void ProcessClone(CloningProcess& process) override;

    int m_eSortingMode;

    void SetSelectiveUpdate(bool bValue);
    void SetSelectiveUpdateTransforms(bool bValue);
    void SetArraySize(unsigned int size);
};

FNV_NI_LAYOUT_CHECK(NiSortAdjustNode_mode_offset, offsetof(NiSortAdjustNode, m_eSortingMode), 0xac, 0xe8);
FNV_NI_LAYOUT_CHECK(NiSortAdjustNode_size, sizeof(NiSortAdjustNode), 0xb0, 0xf0);
