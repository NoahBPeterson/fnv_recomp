#pragma once

// PC 00b57420/00b578a0/00b54630 use one initialisation bit and the same
// global entry points. Final cleanup is also called by Renderer::Kill.
extern bool DAT_011f91c6;
void __cdecl BSShaderManager_Initialize();
void __cdecl BSShaderManager_Free(bool finalKill);
void __cdecl DistantLODShaderProperty_ClearStaticMaps();
void __cdecl ParticleShader_Free();
void __cdecl BoltShader_Free();
void __cdecl ClearRefObject();
