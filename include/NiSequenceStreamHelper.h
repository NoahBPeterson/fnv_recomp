#pragma once

#include "NiObjectNET.h"
#include "NiLayoutCheck.h"

// 010983BC: all five stream/equality entries forward to NiObjectNET.
// Only the type identity and the deleting destructor differ.
class NiSequenceStreamHelper : public NiObjectNET
{
public:
    ~NiSequenceStreamHelper() override;
    static NiObject* CreateObject();
    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
};

FNV_NI_LAYOUT_CHECK(SequenceHelperSize, sizeof(NiSequenceStreamHelper), 0x18, 0x30);
