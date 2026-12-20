
// src/fallout_shared/tempeffects/bstempeffectgeometrydecal_o2_variant.cpp - flag-variant unit created 2026-10-17 by flag_variants.py for src/fallout_shared/tempeffects/bstempeffectgeometrydecal.cpp functions whose prologue its flags cannot
// produce (frameless code in an /Od unit). Declarations copied from that unit's skeleton; move the functions to their real unit once identified.

// src/fallout_shared/tempeffects/bstempeffectgeometrydecal.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/fallout shared/tempeffects/bstempeffectgeometrydecal.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.
#include "../../../include/NiRTTI.h"
#include "../../../include/BSDismemberSkinInstance.h"
#include "../../../include/BSTempEffectGeometryDecal.h"
extern const NiRTTI g_011d6b04;
extern unsigned char* DAT_011f5b04;
unsigned char* NiParallelUpdateTaskManager_Get();
extern "C" void __cdecl PowFloat(float, int);
void __cdecl ForwardFloatAndInt(float f, int i);
struct NiFixedString;
extern NiFixedString* DAT_011c6228;
NiFixedString* __cdecl FixedStrings_GetDecal();
extern const NiRTTI g_011f5b2c;
void* __cdecl __Dummy_00b6fef0(void* p, unsigned int size);
struct FUN_00685e60_shell
{
    void __thiscall NiSkinPartition_ReplacePartitions(unsigned int, unsigned int);
};
extern "C" void __cdecl _delete(void* p, unsigned int size);

extern "C" void __cdecl _Call_a5d3a0();
extern int DAT_0109e47c;
struct FUN_00a81f90_class
{
    void* __thiscall NiSkinPartition_NiSkinPartition();
};
// @fnv 0x00a81f90
// src: EXE 0x00a81f90
// pdb: NiSkinPartition::NiSkinPartition | NiSkinPartition.obj | retail, upstream name already matches, high
void* __thiscall FUN_00a81f90_class::NiSkinPartition_NiSkinPartition()
{
    _Call_a5d3a0();
    *(int*)this = (int)&DAT_0109e47c;
    *(int*)((char*)this + 0xc) = 0;
    return this;
}

// PC 0x00a85580: the NiSkinInstance destructor lives with the skin factory.
