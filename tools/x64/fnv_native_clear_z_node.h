#pragma once

#include "NiNode.h"

class BSClearZNode : public NiNode
{
public:
    static const NiRTTI ms_RTTI;
    BSClearZNode();
    ~BSClearZNode() override;
    NiObject* MakeClone(CloningProcess& process) override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    const NiRTTI* GetRTTI() const override;
    void OnVisible(NiCullingProcess&) override;

private:
    bool useCustomFrustum;
    bool clearEnabled;
    float farPlane;
    float nearPlane;
};

#if defined(_M_IX86)
static_assert(sizeof(BSClearZNode) == 0xb8);
#endif
