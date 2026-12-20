#pragma once

class BSShaderPPLightingProperty;
class NiTexture;

namespace BSShaderTextures
{
    // Borrow a normal map or the manager's default. Neither call retains it.
    NiTexture* __stdcall GetNormalMap(const BSShaderPPLightingProperty* property, unsigned layer);
    void __stdcall SetNormalMap(BSShaderPPLightingProperty* property, unsigned stage, unsigned layer);
}
