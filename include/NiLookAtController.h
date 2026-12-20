#pragma once

#include "NiTimeController.h"
#include "NiAVObject.h"

class StrArr;

// pdb: class NiLookAtController, size 0x3c, bases: NiTimeController, 2 members
class NiLookAtController : public NiTimeController
{
public:
    bool IsTransformController() const override { return true; }
    NiLookAtController();
    virtual ~NiLookAtController();
    virtual const NiRTTI* GetRTTI() const;
    virtual NiObject* MakeClone(CloningProcess& process);
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    virtual void GetViewerStrings(NiViewerStringsArray* strings);
    virtual void ProcessClone(CloningProcess& process);
    virtual void Update(NiUpdateData& UpdateData);

    void* Destroy(unsigned int flags);
    void* FUN_00a4cd40(unsigned int flags);
    NiLookAtController* CreateClone_00a4cd60(void* process);
    void LookupAndLinkItem(void* item);
    void AppendString(StrArr* strings);
    bool GetFlip() const;
    unsigned short GetAxis() const;
    bool IsActive() const;

    unsigned short m_uFlags; // +0x34, followed by alignment padding
    NiAVObject* m_pkLookAt;
};
