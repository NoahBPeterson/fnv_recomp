#pragma once

#include "NiNode.h"

class BSClearZNode : public NiNode
{
public:
    BSClearZNode();
    const NiRTTI* GetRTTI() const override;
    void OnVisible(NiCullingProcess&) override;

private:
    bool useCustomFrustum;
    bool clearEnabled;
    float farPlane;
    float nearPlane;
};
