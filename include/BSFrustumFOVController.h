#pragma once

#include "NiFloatInterpController.h"

// pdb: class BSFrustumFOVController, size 0x38, bases: NiFloatInterpController, 0 members
class BSFrustumFOVController : public NiFloatInterpController
{
public:
    virtual ~BSFrustumFOVController();
    virtual const NiRTTI* GetRTTI() const;
    virtual NiObject* MakeClone(CloningProcess& process);
    virtual void LoadBinary(NiStream& stream);
    virtual void LinkObject(NiStream& stream);
    virtual bool RegisterStreamables(NiStream& stream);
    virtual void SaveBinary(NiStream& stream);
    virtual bool IsEqual(NiObject* object) const;
    virtual void GetViewerStrings(NiViewerStringsArray* strings);
    virtual void Update(NiUpdateData& UpdateData);
    bool TargetIsRequired(NiObjectNET* object) const override;
    virtual void UpdateFloatValue(float* value);

    void CopyMemberData(BSFrustumFOVController* clone, CloningProcess* process);
    void CopyMemberData();
    void GetFieldOfView(float& fValue);

    static NiObject* CreateObject();
};
