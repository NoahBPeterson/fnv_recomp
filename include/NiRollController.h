#pragma once

#include "NiFloatController.h"


// pdb: class NiRollController, size 0x3c, bases: NiFloatController, 0 members
class NiRollController : public NiFloatController
{
public:
    bool TargetIsRequiredType() const override { return HasAVObjectTarget(); }
    static const NiRTTI ms_RTTI;
    bool IsTransformController() const override { return true; }
    NiRollController();
    virtual ~NiRollController();
    const NiRTTI* GetRTTI() const override;
    virtual NiObject* MakeClone(CloningProcess& process);
    virtual void LoadBinary(NiStream& stream);
    virtual void LinkObject(NiStream& stream);
    virtual bool RegisterStreamables(NiStream& stream);
    virtual void SaveBinary(NiStream& stream);
    virtual bool IsEqual(NiObject* object) const;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    virtual void Update(NiUpdateData& update);

    NiObject* CreateClone_00a486f0(CloningProcess& process);
    void Update_00a485e0(NiUpdateData& update);
    void FUN_00a57990();
    void* DestroyIfFlagged(unsigned int flags);
};
