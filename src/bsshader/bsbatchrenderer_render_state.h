#pragma once

// 0x00b97c10 clears 0x54 bytes of lock counts and 0x3fc bytes of state indices.
// Several render states share one lock. An index of -1 means no lock.
extern int DAT_011ff9d8[21];
extern int DAT_011ffa30[255];
extern unsigned int DAT_011f91b8; // render mode
extern bool DAT_011ad80f;         // depth bias enabled
extern float DAT_01200458;        // current depth bias

void InitializeShaderBufferTables();
void __cdecl BSRenderState_SetRenderState(unsigned int state, unsigned int value, unsigned int lock);
void __cdecl BSRenderState_SetZEnable(bool enabled, int lock);
void __cdecl BSRenderState_SetZFunc(int function, int lock);
void __cdecl UpdateRendererStateCount(bool stencil, int lock);
void __cdecl BSRenderState_SetZWriteEnable(unsigned char enabled, unsigned int lock);
void __cdecl BSRenderState_SetDepthBias(float bias, int lock);
