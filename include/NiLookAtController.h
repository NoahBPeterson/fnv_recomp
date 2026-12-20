#pragma once

#include "NiTimeController.h"
#include "NiAVObject.h"


// pdb: class NiLookAtController, size 0x3c, bases: NiTimeController, 2 members
class NiLookAtController : public NiTimeController
{
public:
    bool TargetIsRequiredType() const override { return HasAVObjectTarget(); }
    static const NiRTTI ms_RTTI;
    bool IsTransformController() const override { return true; }
    NiLookAtController();
    virtual ~NiLookAtController();
    const NiRTTI* GetRTTI() const override;
    virtual NiObject* MakeClone(CloningProcess& process);
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    virtual void ProcessClone(CloningProcess& process);
    virtual void Update(NiUpdateData& UpdateData);

    void* Destroy(unsigned int flags);
    void* FUN_00a4cd40(unsigned int flags);
    NiLookAtController* CreateClone_00a4cd60(void* process);
    void LookupAndLinkItem(void* item);
    bool GetFlip() const;
    unsigned short GetAxis() const;
    bool IsActive() const;

    unsigned short m_uFlags; // +0x34, followed by alignment padding
    NiAVObject* m_pkLookAt;
};
