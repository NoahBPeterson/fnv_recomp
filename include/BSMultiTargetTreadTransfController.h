#pragma once

#include "NiInterpController.h"
#include "NiQuatTransform.h"

class BSBlendTreadTransfInterpolator;

// pdb: class BSMultiTargetTreadTransfController, size 0x44, bases: NiInterpController, 4 members
class BSMultiTargetTreadTransfController : public NiInterpController
{
public:
    BSMultiTargetTreadTransfController();
    BSMultiTargetTreadTransfController(unsigned short count, unsigned short links);
    ~BSMultiTargetTreadTransfController() override;
    static NiObject* __cdecl CreateObject();
    NiObject* MakeClone(CloningProcess& process) override;
    void LoadBinary(NiStream& stream) override;
    void Update(NiUpdateData& update) override;
    bool TargetIsRequiredType() const override { return HasAVObjectTarget(); }
    const NiRTTI* GetRTTI() const override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    unsigned short GetTargetCount() const override;
    const char* GetTargetName(unsigned short index) const override;
    unsigned short GetTargetIndex(const char* name) const override;
    unsigned short GetTargetIndex(const NiFixedString& id) const override;
    NiInterpolator* GetInterpolator(unsigned short index) const override;
    void SetInterpolator(NiInterpolator*, unsigned short) override;
    NiInterpolator* GetInterpolatorAtIndex(unsigned short) override;
    void SetInterpolatorForTarget(NiInterpolator*, unsigned short) override;
    NiBlendInterpolator* GetBlendInterpolator(unsigned short index, bool, bool, float, unsigned char) override;
    void SetActiveTimeRange(float start, float end) override;
    bool ControlsTransform(NiInterpolator* interpolator, unsigned short) const override;

    // Target slots are distinct from the (possibly shared) blend entries.
    // A31EF1 passes a borrowed pair of transforms, followed by the interned target name.
    struct TargetLink
    {
        NiQuatTransform start;
        NiQuatTransform end;
        const char* name;
    };

    struct TargetSlot
    {
        unsigned short blendIndex;
        NiAVObject* target;
        TargetLink* link;
    };

    unsigned short FindTarget(NiAVObject* target) const;
    void SetInterpolatorTarget(unsigned short index, NiAVObject* target);
    void SetTargetEntry(unsigned short index, NiAVObject* target, unsigned short blendIndex, TargetLink* link);
    unsigned short AddInterpolatorTarget(NiAVObject* target, unsigned short blendIndex, TargetLink* link);
    void RemoveNodeRecurse(NiAVObject* object);

    void AllocateStorage(unsigned short count, unsigned short links);

    BSBlendTreadTransfInterpolator* entries;
    unsigned short blendCount;
    TargetSlot** targets;
    unsigned short targetCount;
};

static_assert(sizeof(void*) != 4 || (sizeof(BSMultiTargetTreadTransfController::TargetLink) == 0x44 &&
    offsetof(BSMultiTargetTreadTransfController::TargetLink, end) == 0x20 &&
    offsetof(BSMultiTargetTreadTransfController::TargetLink, name) == 0x40));
static_assert(sizeof(void*) != 4 || (sizeof(BSMultiTargetTreadTransfController) == 0x44 &&
    offsetof(BSMultiTargetTreadTransfController, entries) == 0x34 &&
    offsetof(BSMultiTargetTreadTransfController, blendCount) == 0x38 &&
    offsetof(BSMultiTargetTreadTransfController, targets) == 0x3c &&
    offsetof(BSMultiTargetTreadTransfController, targetCount) == 0x40));
static_assert(sizeof(void*) != 4 || (sizeof(BSMultiTargetTreadTransfController::TargetSlot) == 0x0c &&
    offsetof(BSMultiTargetTreadTransfController::TargetSlot, target) == 4 &&
    offsetof(BSMultiTargetTreadTransfController::TargetSlot, link) == 8));
