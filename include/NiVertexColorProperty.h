#pragma once

#include "NiProperty.h"
#include "NiLayoutCheck.h"
#include <stddef.h>

// The PC vtable at 0x0109b72c uses a 0x1c-byte object, including the
// natural tail padding after the flag word. Only the word is streamed.
class NiVertexColorProperty : public NiProperty
{
  public:
    NiVertexColorProperty() throw();
    ~NiVertexColorProperty() override;
    static const NiRTTI ms_RTTI;
    static NiObject* CreateObject();

    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    enum NiProperty::Type GetType() const override { return VERTEX_COLOR; }

    unsigned short m_uiObjectFlags;
};

FNV_NI_LAYOUT_CHECK(NiVertexColorProperty_size, sizeof(NiVertexColorProperty), 0x1c, 0x38);
FNV_NI_LAYOUT_CHECK(NiVertexColorProperty_flags, offsetof(NiVertexColorProperty, m_uiObjectFlags), 0x18, 0x30);
