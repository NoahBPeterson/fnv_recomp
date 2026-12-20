#pragma once

#include "BSRangeNode.h"

// pdb: class BSDebrisNode, size 0xe0 (here 0xb0), bases: BSRangeNode, 0 members
class BSDebrisNode : public BSRangeNode
{
public:
    BSDebrisNode() {}
    bool IsEqual(NiObject* object) const override;
};
