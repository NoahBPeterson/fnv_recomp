#pragma once

// Win32 keeps two independent selections. A forced 1.x renderer still uses
// the adapter's highest pixel profile when a caller explicitly asks for it.
namespace BSShaderLevels
{
    extern int renderer;              // 011F91C0
    extern unsigned int pixel;        // 011F91BC
    extern unsigned int shadowMode;   // 011F91B0
    extern unsigned int shadowFilter; // 011F948C
    extern unsigned char useNoiseMap; // 011AD80C
}

void __cdecl DetectGpuVendor(unsigned int pixelVersion, unsigned int vertexVersion, bool forceLow,
                             const char* adapterDescription, const char* driver, int instructionSlots);
void __cdecl BSShaderManager_SetShadowFilter(unsigned int requested);
void __cdecl BSShaderManager_SetUseNoiseMap(unsigned char value);
