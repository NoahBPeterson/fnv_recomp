#pragma once

#include "NiExtraData.h"
#include "NiLayoutCheck.h"

// PC 0109D39C: one interned payload following the base extra-data key.
class NiStringExtraData : public NiExtraData
{
public:
    ~NiStringExtraData() override;
    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream&) override;
    bool RegisterStreamables(NiStream&) override;
    void SaveBinary(NiStream&) override;
    bool IsEqual(NiObject*) const override;
    NiObject* MakeClone(CloningProcess&) override;
    void GetViewerStrings(NiViewerStringsArray*) override;
    const NiFixedString& GetString();
    char BSXFlags_IsEqual(const char*);
    static const NiRTTI ms_RTTI;
    NiFixedString m_kString;
};

FNV_NI_LAYOUT_CHECK(StringExtraSize, sizeof(NiStringExtraData), 0x10, 0x20);
FNV_NI_LAYOUT_CHECK(StringExtraValue, offsetof(NiStringExtraData, m_kString), 0xc, 0x18);
