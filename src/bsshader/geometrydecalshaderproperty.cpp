// src/bsshader/geometrydecalshaderproperty.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/bsshader/geometrydecalshaderproperty.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../include/BSShaderLightingProperty.h"
#include "../../include/NiViewerStrings.h"

// Viewer-only declaration. The PC vtable at 0x010b9828 uses this method
// at +0x60; the inherited viewer needs the original property as its receiver.
class GeometryDecalShaderProperty : public BSShaderLightingProperty
{
  public:
    void GetViewerStrings(NiViewerStringsArray* strings) override;
};

// @fnv 0x00bb44a0
void GeometryDecalShaderProperty::GetViewerStrings(NiViewerStringsArray* strings)
{
    BSShaderLightingProperty::GetViewerStrings(strings);
    // 0x00bb44ac reads the Sky title (0x012005b8), not this property's
    // own descriptor (0x012007a8). Preserve that PC display quirk.
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title("SkyShaderProperty"));
}
