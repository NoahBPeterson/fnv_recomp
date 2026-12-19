#pragma once

class BSShader;
class NiD3DShader;
class NiD3DPass;
class NiShaderConstantMapEntry;
template <class T> class NiPointer;
extern NiD3DPass* DAT_0126f74c;

// Borrowed during a rendering pass. Also reset by BSShaderManager.
namespace BSBatchPass
{
    extern BSShader* currentShader;
    extern unsigned int currentPass;
    extern bool firstPass;
    extern NiPointer<NiShaderConstantMapEntry> vertexConstants[22];
    extern NiPointer<NiShaderConstantMapEntry> pixelConstants[22];
    extern NiPointer<NiD3DPass> shadowPasses[759];
    extern unsigned int vertexEnable[759], pixelEnable[759], vertexDisable[759], pixelDisable[759];

    void SetupADT(NiD3DShader& shader);
    void SetupADT4(NiD3DShader& shader);
    void DisableNonVolatileConstants(NiD3DShader& shader, int pass);
}
