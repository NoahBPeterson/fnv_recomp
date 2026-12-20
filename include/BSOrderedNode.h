#pragma once

#include "NiStream.h"
#include "NiBound.h"
#include "NiNode.h"
#include "NiSphere.h"

class BSOrderedNode : public NiNode
{
  public:
    using NiNode::NiNode;
    bool IsEqual(NiObject* object) const override;

    void LoadBinary(NiStream& kStream) override;
    void SaveBinary(NiStream& kStream) override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    void OnVisible(NiCullingProcess& arCuller) override;

    NiSphere bound;
    bool staticBound;

  private:
    void GetAlphaSortBound(NiBound& result) const
    {
        // PC 0x00524c40 rotates the local center, scales it, then translates it.
        const auto rotate = [this](unsigned row) {
            const auto& r = m_kWorld.m_Rotate.m_pEntry[row];
            return r[0] * bound.m_kCenter + r[1] * bound.y + r[2] * bound.z;
        };
        const float scale = m_kWorld.m_fScale;
        result.m_kCenter.x = rotate(0) * scale + m_kWorld.m_Translate.x;
        result.m_kCenter.y = rotate(1) * scale + m_kWorld.m_Translate.y;
        result.m_kCenter.z = rotate(2) * scale + m_kWorld.m_Translate.z;
        result.m_fRadius = bound.m_fRadius * scale;
    }
};

FNV_NI_LAYOUT_CHECK(BSOrderedNode_bound_offset, offsetof(BSOrderedNode, bound), 0xac, 0xe8);
FNV_NI_LAYOUT_CHECK(BSOrderedNode_static_offset, offsetof(BSOrderedNode, staticBound), 0xbc, 0xf8);
FNV_NI_LAYOUT_CHECK(BSOrderedNode_size_check, sizeof(BSOrderedNode), 0xc0, 0x100);
