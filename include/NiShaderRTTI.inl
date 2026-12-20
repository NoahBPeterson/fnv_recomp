// Compiled by NiRTTI in the game and as a separate provider in the module probe.
#include "NiShaderRTTI.h"

namespace NiShaderTypes
{
    // @fnv 0x00fb60d0 (descriptor 0x011f5d08)
    const NiRTTI NiShader("NiShader", nullptr);
    // @fnv 0x00fc74e0 (descriptor 0x0126f75c)
    const NiRTTI NiD3DShaderInterface("NiD3DShaderInterface", &NiShader);
    // @fnv 0x00fc74c0 (descriptor 0x0126f754)
    const NiRTTI NiD3DShader("NiD3DShader", &NiD3DShaderInterface);
    // @fnv 0x00fc7300 (descriptor 0x0126f554)
    const NiRTTI NiD3DDefaultShader("NiD3DDefaultShader", &NiD3DShader);
    // @fnv 0x00fb9c50 (descriptor 0x011fed88)
    const NiRTTI ShadowLightShader("ShadowLightShader", &NiD3DDefaultShader);
    // @fnv 0x00fb9c80 (descriptor 0x011fedc8)
    const NiRTTI BSShaderBloodSplatter("BSShaderBloodSplatter", &NiD3DDefaultShader);
    // @fnv 0x00fb9cc0 (descriptor 0x011ff498)
    const NiRTTI WaterShader("WaterShader", &NiD3DDefaultShader);
    // @fnv 0x00fb9f40 (descriptor 0x011ff8d8)
    const NiRTTI SkyShader("SkyShader", &NiD3DDefaultShader);
    // @fnv 0x00fba110 (descriptor 0x012003f8)
    const NiRTTI ParticleShader("ParticleShader", &NiD3DDefaultShader);
    // @fnv 0x00fba1d0 (descriptor 0x01200508)
    const NiRTTI TallGrassShader("TallGrassShader", &NiD3DDefaultShader);
    // @fnv 0x00fba460 (descriptor 0x012005c0)
    const NiRTTI PrecipitationShader("PrecipitationShader", &NiD3DDefaultShader);
    // @fnv 0x00fba530 (descriptor 0x01200610)
    const NiRTTI SpeedTreeLeafShader("SpeedTreeLeafShader", &NiD3DDefaultShader);
    // @fnv 0x00fba6b0 (descriptor 0x012007bc)
    const NiRTTI BSDistantTreeShader("BSDistantTreeShader", &NiD3DDefaultShader);
    // @fnv 0x00fba920 (descriptor 0x01201f20)
    const NiRTTI Lighting30Shader("Lighting30Shader", &NiD3DDefaultShader);
    // @fnv 0x00fba980 (descriptor 0x01201f5c)
    const NiRTTI BoltShader("BoltShader", &NiD3DDefaultShader);
    // @fnv 0x00fbab00 (descriptor 0x01201fc8)
    const NiRTTI BeamShader("BeamShader", &NiD3DDefaultShader);
    // @fnv 0x00fbab40 (descriptor 0x01201fd8)
    const NiRTTI VolumetricFogShader("VolumetricFogShader", &NiD3DDefaultShader);
    // @fnv 0x00fbab60 (descriptor 0x01202040)
    const NiRTTI BSShaderNoLighting("BSShaderNoLighting", &NiD3DDefaultShader);
    // @fnv 0x00fbac30 (descriptor 0x012021b8)
    const NiRTTI TileShader("TileShader", &NiD3DDefaultShader);
    // @fnv 0x00fbac70 (descriptor 0x01202228)
    const NiRTTI GeometryDecalShader("GeometryDecalShader", &NiD3DDefaultShader);
    // @fnv 0x00fbacc0 (descriptor 0x012022b4)
    const NiRTTI ParallaxShader("ParallaxShader", &ShadowLightShader);
    // @fnv 0x00fbad10 (descriptor 0x01202328)
    const NiRTTI SkinShader("SkinShader", &ShadowLightShader);
    // @fnv 0x00fbad30 (descriptor 0x01202330)
    const NiRTTI HairShader("HairShader", &ShadowLightShader);
    // @fnv 0x00fbad50 (descriptor 0x0120233c)
    const NiRTTI SpeedTreeFrondShader("SpeedTreeFrondShader", &NiD3DDefaultShader);
    // @fnv 0x00fbad70 (descriptor 0x01202348)
    const NiRTTI SpeedTreeBranchShader("SpeedTreeBranchShader", &ShadowLightShader);
    // @fnv 0x00fbadc0 (descriptor 0x012023c8)
    const NiRTTI DistantLODShader("DistantLODShader", &NiD3DDefaultShader);
    // @fnv 0x00fc75c0 (descriptor 0x0126f9d8)
    const NiRTTI NiDX9FragmentShader("NiDX9FragmentShader", &NiD3DShader);
    // @fnv 0x00fc7600 (descriptor 0x0126f9f0)
    const NiRTTI NiDX9ErrorShader("NiDX9ErrorShader", &NiD3DShader);
}
