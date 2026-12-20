#pragma once

#include "NiNode.h"
#include "NiSkinInstance.h"
#include "NiSkinData.h"
#include <cstring>

struct FnvLimbBones
{
    // PC 011DF268 and 011DF270. The intervening bytes do not belong to the count.
    unsigned& count;
    NiNode* (&nodes)[256];

    void Reset()
    {
        std::memset(nodes, 0, sizeof(nodes));
        count = 0;
    }

    bool Append(NiNode* node)
    {
        if (count >= 256)
            return false;
        nodes[count++] = node;
        return true;
    }

    bool ContainsBone(NiSkinInstance* skin)
    {
        const unsigned size = skin->GetSkinData()->GetBoneCount();
        auto* links = skin->GetBones();
        for (unsigned j = 0; j < size; ++j)
            for (unsigned k = 0; k < count; ++k)
                if (nodes[k] == links[j])
                    return true;
        return false;
    }
};
