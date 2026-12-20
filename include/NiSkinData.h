#pragma once

#include "NiObject.h"
#include "NiPointer.h"
#include "NiTransform.h"

struct SkinBoneData;

// PC 0x48. Before 10.1.0.101 the skin data owns the partition link
// until NiSkinInstance::PostLinkObject moves it to the instance.
class NiSkinData : public NiObject
{
public:
    NiPointer<NiObject> m_sp;
    NiTransform m_kSkinTransform;
    SkinBoneData* m_pBoneData;
    unsigned int m_uiBoneCount;

    NiSkinData();
    NiSkinData(unsigned count, SkinBoneData* bones, const NiTransform& rootToSkin, NiPoint3* vertices);
    ~NiSkinData() override;
    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    static const NiRTTI ms_kRTTI;

    unsigned int GetBoneCount();
    void FreeBoneVertData();
    void ComputeBoneBounds(NiPoint3* vertices);
};

NiObject* NiSkinData_CreateObject();
