#pragma once

#include "NiProperty.h"
#include "NiLayoutCheck.h"
#include <stddef.h>

class NiZBufferProperty : public NiProperty
{
  public:
    NiZBufferProperty() throw();
    ~NiZBufferProperty() override;
    static const NiRTTI ms_RTTI;

    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    enum NiProperty::Type GetType() const override { return ZBUFFER; }

    unsigned short m_usFlags;
};

FNV_NI_LAYOUT_CHECK(NiZBufferProperty_size, sizeof(NiZBufferProperty), 0x1c, 0x38);
FNV_NI_LAYOUT_CHECK(NiZBufferProperty_flags, offsetof(NiZBufferProperty, m_usFlags), 0x18, 0x30);
