#pragma once

#include "../../include/BSShaderProperty.h"

class BSShader;
class BSShaderPPLightingProperty;

namespace BSBatchPass
{
    void SetupTextureEffect(BSShader& shader, NiGeometry* geometry, BSShaderPPLightingProperty* property,
                            BSShaderProperty::ShaderPassEntry* key);
}
