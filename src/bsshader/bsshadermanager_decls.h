#ifndef FNV_BSSHADERMANAGER_DECLS_H
#define FNV_BSSHADERMANAGER_DECLS_H
#include "../../include/BSShaderLevels.h"

// 00b55bb0 populates these slots. The last follows the shader cache.
template <class T> class NiPointer;
class NiTexture;
extern NiPointer<NiTexture> DAT_011f9510, DAT_011f9514, DAT_011f9518, DAT_011f951c;
extern NiPointer<NiTexture> DAT_011f9520, DAT_011f9524, DAT_011f9528, DAT_011f952c;
extern NiPointer<NiTexture> DAT_011f9530, DAT_011f9534, DAT_011f9538, DAT_011f953c;
extern NiPointer<NiTexture> DAT_011f9540, DAT_011f9544, DAT_011f95d4;
void ReleaseShaderTextures();
void __cdecl BSShaderManager_GenerateNormalizationCubeMap();
#endif
