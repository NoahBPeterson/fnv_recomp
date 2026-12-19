#pragma once

class NiTexture;

// The manager retains both textures. A draw borrows them for its pass.
NiTexture* BSShaderManager_GetProjectedShadowTexture();
void BSShaderManager_SetProjectedShadowTexture(NiTexture* texture);
NiTexture* BSShaderManager_GetProjectedShadowMaskTexture();
void BSShaderManager_SetProjectedShadowMaskTexture(void* texture);

void __stdcall ShadowLightShader_SetProjectedShadowMap(unsigned stage);
void __stdcall ShadowLightShader_SetProjectedShadowMaskMap(unsigned stage);
void __stdcall ShadowLightShader_SetProjectedShadowMapsForPass(unsigned pass);
