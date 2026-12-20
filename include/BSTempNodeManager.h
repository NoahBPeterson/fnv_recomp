#pragma once

#include "NiNode.h"

// The manager owns the update clock; its children hold the remaining durations.
class BSTempNodeManager : public NiNode
{
public:
    BSTempNodeManager();
    ~BSTempNodeManager() override;
    static const NiRTTI ms_kRTTI;
    const NiRTTI* GetRTTI() const override;
    void UpdateDownwardPass(NiUpdateData&, unsigned) override;
    void UpdateSelectedDownwardPass(NiUpdateData&, unsigned) override;
    void UpdateRigidDownwardPass(NiUpdateData&, unsigned) override;
    void RemoveExpired(float time);

private:
    float lastUpdate;
};
