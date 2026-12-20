#pragma once

#include "NiTimeController.h"
#include "NiFloatData.h"

// pdb: class NiFloatController, size 0x3c, bases: NiTimeController, 2 members
class NiFloatController : public NiTimeController
{
public:
    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    virtual ~NiFloatController();
    virtual void LoadBinary(NiStream& stream);
    virtual void LinkObject(NiStream& stream);
    virtual bool RegisterStreamables(NiStream& stream);
    virtual void SaveBinary(NiStream& stream);
    virtual bool IsEqual(NiObject* object) const;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    virtual void ProcessClone(CloningProcess& process);

    TimedAnimationKey* GetFloatKeys(unsigned int& numKeys, NiAnimationKey::KeyType& keyType,
                                    unsigned char& keySize);
    void CopyInterpTo(NiFloatController* destination, void* process);
    void FUN_00a6cfe0(NiFloatController* destination, void* process);

    unsigned int m_uiLastIdx; // src: XBOX_RETAIL_PDB +0x34 (old: unk34)
    NiFloatData* m_spFloatData;
};
