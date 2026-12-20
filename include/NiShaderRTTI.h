#pragma once

#include "NiRTTI.h"

// PC shaders compare descriptor addresses. The game type chain is not
// the C++ base list: NiShader is a root and BSShader has no separate entry.
namespace NiShaderTypes
{
    extern const NiRTTI NiShader;
    extern const NiRTTI NiD3DShaderInterface;
    extern const NiRTTI NiD3DShader;
    extern const NiRTTI NiD3DDefaultShader;
    extern const NiRTTI ShadowLightShader;
    extern const NiRTTI BSShaderBloodSplatter;
    extern const NiRTTI WaterShader;
    extern const NiRTTI SkyShader;
    extern const NiRTTI ParticleShader;
    extern const NiRTTI TallGrassShader;
    extern const NiRTTI PrecipitationShader;
    extern const NiRTTI SpeedTreeLeafShader;
    extern const NiRTTI BSDistantTreeShader;
    extern const NiRTTI Lighting30Shader;
    extern const NiRTTI BoltShader;
    extern const NiRTTI BeamShader;
    extern const NiRTTI VolumetricFogShader;
    extern const NiRTTI BSShaderNoLighting;
    extern const NiRTTI TileShader;
    extern const NiRTTI GeometryDecalShader;
    extern const NiRTTI ParallaxShader;
    extern const NiRTTI SkinShader;
    extern const NiRTTI HairShader;
    extern const NiRTTI SpeedTreeFrondShader;
    extern const NiRTTI SpeedTreeBranchShader;
    extern const NiRTTI DistantLODShader;
    extern const NiRTTI NiDX9FragmentShader;
    extern const NiRTTI NiDX9ErrorShader;
}
