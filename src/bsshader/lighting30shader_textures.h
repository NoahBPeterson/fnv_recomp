#pragma once

#include "lighting30shader_property.h"

class NiD3DPass;

// These pass setup helpers share the game's borrowed texture bindings.
// They take the pass explicitly; none reads a member of Lighting30Shader.
namespace Lighting30 {
void SetHeightMap(NiD3DPass* pass, Lighting30ShaderProperty* property, unsigned stage);
void SetHairMaps(NiD3DPass* pass, Lighting30ShaderProperty* property);
void SetLayerMaps(NiD3DPass* pass, Lighting30ShaderProperty* property, bool glow);
void SetNormalOnly(NiD3DPass* pass, Lighting30ShaderProperty* property);
void SetProjShadowMaps(NiD3DPass* pass);
void SetEnvironmentMap(NiD3DPass* pass, Lighting30ShaderProperty* property, unsigned passEnum);
void SetEnvironmentMask(NiD3DPass* pass, Lighting30ShaderProperty* property);
void SetNormalMap(NiD3DPass* pass, Lighting30ShaderProperty* property, unsigned stage);
}
