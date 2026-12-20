#pragma once

#include "NiNode.h"

// pdb: class BSTempNode, size 0xe0 (here 0xb0), bases: NiNode, 1 members
class BSTempNode : public NiNode
{
public:
    BSTempNode(float afTime);
    ~BSTempNode() override;
    static const NiRTTI ms_kRTTI;
    const NiRTTI* GetRTTI() const override;

    union
    {
        float time;
        float fTime;
    };
};
