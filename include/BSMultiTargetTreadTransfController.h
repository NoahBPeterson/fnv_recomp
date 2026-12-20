#pragma once

#include "NiInterpController.h"

class BSBlendTreadTransfInterpolator;

// pdb: class BSMultiTargetTreadTransfController, size 0x44, bases: NiInterpController, 4 members
class BSMultiTargetTreadTransfController : public NiInterpController
{
public:
    bool TargetIsRequiredType() const override { return HasAVObjectTarget(); }
    const NiRTTI* GetRTTI() const override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    virtual NiInterpolator* GetInterpolator(unsigned short index) const;

    // Target slots are distinct from the (possibly shared) blend entries.
    struct TargetSlot
    {
        unsigned short blendIndex;
        NiAVObject* target;
        void* link;
    };

    unsigned short FindTarget(NiAVObject* target) const;
    void SetInterpolatorTarget(unsigned short index, NiAVObject* target);
    void SetTargetEntry(unsigned short index, NiAVObject* target, unsigned short blendIndex, void* link);
    unsigned short AddInterpolatorTarget(NiAVObject* target, unsigned short blendIndex, void* link);
    void RemoveNodeRecurse(NiAVObject* object);

    void AllocateStorage(unsigned short count, unsigned short links);

    BSBlendTreadTransfInterpolator* entries;
    unsigned short blendCount;
    TargetSlot** targets;
    unsigned short targetCount;
};

static_assert(sizeof(void*) != 4 || (sizeof(BSMultiTargetTreadTransfController) == 0x44 &&
    offsetof(BSMultiTargetTreadTransfController, entries) == 0x34 &&
    offsetof(BSMultiTargetTreadTransfController, blendCount) == 0x38 &&
    offsetof(BSMultiTargetTreadTransfController, targets) == 0x3c &&
    offsetof(BSMultiTargetTreadTransfController, targetCount) == 0x40));
static_assert(sizeof(void*) != 4 || (sizeof(BSMultiTargetTreadTransfController::TargetSlot) == 0x0c &&
    offsetof(BSMultiTargetTreadTransfController::TargetSlot, target) == 4 &&
    offsetof(BSMultiTargetTreadTransfController::TargetSlot, link) == 8));
