// These constructors are represented inconsistently by the matching CRT
// units. Recreate their registration once from the retail .CRT table order:
// NiAnimationSDM (0x00f35420), NiParticleSDM (0x00f38230), NiCollisionSDM
// (0x00f52fa0), root NiMainSDM (0x00fb56c0), and NiDX9SDM (0x00fc72d0).
#include "fnv_native_sdm.h"

void InitializeGameSystems();
void NiMainSDM_Shutdown();
void NiAnimationSDM_Init();
void ShutdownAnimationClasses();
void NiParticleSDM_Init();
void NiParticleSDM_Shutdown();
void InitNiStreamCallbacks();
void NiCollisionSDM_Shutdown();
namespace fnv_00e91dc0 { void NiDX9RendererSDM_Init(); }
void NiDX9RendererSDM_Shutdown();

void FnvSdm::RegisterGameLibraries()
{
    NiStaticDataManager_SetRootLibrary(InitializeGameSystems, NiMainSDM_Shutdown);
    NiStaticDataManager_AddLibrary(NiAnimationSDM_Init, ShutdownAnimationClasses);
    NiStaticDataManager_AddLibrary(NiParticleSDM_Init, NiParticleSDM_Shutdown);
    NiStaticDataManager_AddLibrary(InitNiStreamCallbacks, NiCollisionSDM_Shutdown);
    NiStaticDataManager_AddLibrary(fnv_00e91dc0::NiDX9RendererSDM_Init, NiDX9RendererSDM_Shutdown);
}
