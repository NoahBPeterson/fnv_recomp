#pragma once

#include "NiProperty.h"
#include "NiLayoutCheck.h"
#include <stddef.h>

// PC vtable 0x010a02e4. Only the flag word is streamed, not the tail padding.
class NiSpecularProperty : public NiProperty
{
  public:
    NiSpecularProperty() throw();
    ~NiSpecularProperty() override;
    static const NiRTTI ms_RTTI;
    static NiObject* CreateObject();

    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    enum NiProperty::Type GetType() const override;

    unsigned short m_uFlags;
};

FNV_NI_LAYOUT_CHECK(NiSpecularProperty_size, sizeof(NiSpecularProperty), 0x1c, 0x38);
FNV_NI_LAYOUT_CHECK(NiSpecularProperty_flags, offsetof(NiSpecularProperty, m_uFlags), 0x18, 0x30);
