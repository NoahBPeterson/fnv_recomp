#pragma once

#include "NiFloatController.h"

class StrArr;

// pdb: class NiRollController, size 0x3c, bases: NiFloatController, 0 members
class NiRollController : public NiFloatController
{
public:
    bool IsTransformController() const override { return true; }
    NiRollController();
    virtual ~NiRollController();
    virtual const NiRTTI* GetRTTI() const;
    virtual NiObject* MakeClone(CloningProcess& process);
    virtual void LoadBinary(NiStream& stream);
    virtual void LinkObject(NiStream& stream);
    virtual bool RegisterStreamables(NiStream& stream);
    virtual void SaveBinary(NiStream& stream);
    virtual bool IsEqual(NiObject* object) const;
    virtual void GetViewerStrings(NiViewerStringsArray* strings);
    virtual void Update(NiUpdateData& update);

    void AppendString(StrArr* strings);
    void GetViewerStrings_00a48790(StrArr* strings);
    NiObject* CreateClone_00a486f0(CloningProcess& process);
    void Update_00a485e0(NiUpdateData& update);
    void FUN_00a57990();
    void* DestroyIfFlagged(unsigned int flags);
};
