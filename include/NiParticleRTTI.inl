// Shared by the full game's initializer unit and the scene-only archive.
// PC A7B610 stores two pointers. The constructor does not read the parent.
#include "NiParticleTypes.h"
#include "NiGeometryRTTI.h"
#include "NiControllerTypes.h"

extern NiRTTI DAT_011f49e4; // NiTimeController, owned by the scene module.

// @fnv 0x00fbaf30
const NiRTTI NiParticleTypes::System("NiParticleSystem", &NiGeometryTypes::NiParticles);
// @fnv 0x00fbaf50
const NiRTTI NiParticleTypes::EmitterController("NiPSysEmitterCtlr", &NiParticleTypes::ModifierController);
// @fnv 0x00fbb030
const NiRTTI NiParticleTypes::MeshSystem("NiMeshParticleSystem", &NiParticleTypes::System);
// @fnv 0x00fbb0d0
const NiRTTI NiParticleTypes::StripSystem("BSStripParticleSystem", &NiParticleTypes::System);
// @fnv 0x00fbb180
const NiRTTI NiParticleTypes::UpdateController("NiPSysUpdateCtlr", &DAT_011f49e4);
// @fnv 0x00fbb1e0
const NiRTTI NiParticleTypes::ResetOnLoopController("NiPSysResetOnLoopCtlr", &DAT_011f49e4);
// @fnv 0x00fbb640
const NiRTTI NiParticleTypes::ModifierController("NiPSysModifierCtlr", &NiControllerTypes::SingleInterp);
