#pragma once

class BSShaderAccumulator;
extern int DAT_011f91d8; // enabled passes, including shadow bit 0x10
template <class T> class NiPointer;

// The renderer configures the pool before shader startup. Per-frame reset
// rewinds only the cursor. GetNext returns a borrowed pointer, not a ref.
namespace ShadowAccumulators
{
    extern unsigned int next;                         // 011f9168
    extern unsigned int count;                        // 011f916c
    extern NiPointer<BSShaderAccumulator>* slots;      // 011f9170
}

void __cdecl BSShaderManager_SetMaxShadowMaps(int count);
BSShaderAccumulator* __cdecl BSShaderManager_GetNextAvailableShadowMapAccumulator();
void __cdecl BSShaderManager_ResetNextAvailableShadowMapAccumulator();
bool __cdecl BSShaderManager_GetShadows();
void __cdecl BSShaderManager_EnableShadows(bool enabled);
