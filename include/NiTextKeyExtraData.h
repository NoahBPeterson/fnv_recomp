#pragma once

#include "NiExtraData.h"
#include "NiLayoutCheck.h"

class TimedTextEntry;

// PC 0109827c. The array is owned; text handles inside it are interned.
class NiTextKeyExtraData : public NiExtraData
{
public:
    ~NiTextKeyExtraData() override;
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    static NiObject* CreateObject();
    static const NiRTTI ms_RTTI;

    TimedTextEntry* GetKeys(unsigned int& uiNumKeys) const;
    TimedTextEntry* GetKeys(unsigned int* uiNumKeys);
    TimedTextEntry* GetKeys_00495f30(unsigned int* uiNumKeys);

    unsigned int m_uiNumKeys = 0;
    TimedTextEntry* m_pKeys = nullptr;

private:
    void CopyMembers(NiTextKeyExtraData* destination, CloningProcess& cloning);
};

FNV_NI_LAYOUT_CHECK(TextKeyDataSize, sizeof(NiTextKeyExtraData), 0x14, 0x28);
FNV_NI_LAYOUT_CHECK(TextKeyDataCount, offsetof(NiTextKeyExtraData, m_uiNumKeys), 0xc, 0x18);
FNV_NI_LAYOUT_CHECK(TextKeyDataArray, offsetof(NiTextKeyExtraData, m_pKeys), 0x10, 0x20);
