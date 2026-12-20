
// src/gamebryo2.2/corelibs/niparticle/nipsysinitialrotspeedvarctlr.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/niparticle/nipsysinitialrotspeedvarctlr.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

extern "C" void* NiPSysInitialRotSpeedVarCtlr_ms_RTTI; // src: XBOX_RETAIL_PDB 0x012026d8 (old: g_012026d8)

// @fnv 0x00c29e90
// src: COMMUNITY 0x00c29e90
void* __cdecl NiPSysInitialRotSpeedVarCtlr_GetRTTI()
{
    return &NiPSysInitialRotSpeedVarCtlr_ms_RTTI;
}

void __cdecl NiPSysModifierCtlr_NiPSysModifierCtlr(void);
extern int DAT_010c0e44;

struct FUN_00c32d80
{
    FUN_00c32d80();
};

// @fnv 0x00c32d80
// pdb: NiPSysModifierFloatCtlr::NiPSysModifierFloatCtlr | NiPSysModifierFloatCtlr.obj | retail, call graph, medium
// pdb params: pcModifierName
FUN_00c32d80::FUN_00c32d80()
{
    NiPSysModifierCtlr_NiPSysModifierCtlr();
    *(int*)this = (int)&DAT_010c0e44;
}

extern "C" void* NiPSysInitialRotSpeedVarCtlr_ms_RTTI; // src: XBOX_RETAIL_PDB 0x012026d8 (old: g_012026d8)
void __stdcall NiPSysModifierFloatCtlr_GetViewerStrings(void* p);
void* __cdecl NiViewerStrings_NiGetViewerString_Title(void* p);

struct FUN_00c29f00_Array
{
    void* unk00;
    void* unk04;
    unsigned short unk08;
    unsigned short unk0A;
    unsigned short unk0C;
    unsigned short unk0E;
    void FUN_0096ad30(unsigned int size);
    void FUN_0096ae90(unsigned int index, void** item);
};

// Grows the array if its count has reached capacity, then stores the item obtained from g_012026d8 at the current count.
// @fnv 0x00c29f00
// src: XBOX_PDB 0x00c29f00
// pdb: NiPSysInitialRotSpeedVarCtlr::GetViewerStrings | NiPSysInitialRotSpeedVarCtlr.obj | retail, upstream name already matches, high
// pdb params: pkStrings
void __stdcall NiPSysInitialRotSpeedVarCtlr_GetViewerStrings(FUN_00c29f00_Array* pkStrings)
{
    NiPSysModifierFloatCtlr_GetViewerStrings(pkStrings);
    void* item = NiViewerStrings_NiGetViewerString_Title(NiPSysInitialRotSpeedVarCtlr_ms_RTTI);
    unsigned int count = pkStrings->unk0A;
    if (count >= pkStrings->unk08)
        pkStrings->FUN_0096ad30(count + pkStrings->unk0E);
    pkStrings->FUN_0096ae90(count, &item);
}

extern "C" char DAT_010becbc;
extern "C" void* __cdecl Object_DispatchCommandFour(unsigned int size);

struct SpawnedCtlr
{
    void FUN_00c32d80();
    virtual void v00();
};

struct SpawnedHost
{
    void FUN_00c32de0(SpawnedCtlr* obj, void* a1);
    SpawnedCtlr* CreateSpawnedCtlr(void* a1);
};

// Allocates a 0x40-byte SpawnedCtlr, initialises it and its vtable, passes it to FUN_00c32de0 with a1, and returns it.
// @fnv 0x00c29eb0
// pdb: NiPSysInitialRotSpeedVarCtlr::CreateClone | NiPSysInitialRotSpeedVarCtlr.obj | retail, object-file run extension, low
// pdb note: debug build links it to NiPSysInitialRotSpeedVarCtlr::IsEqual
// pdb params: kCloning
// pdb locals: pkObject
SpawnedCtlr* SpawnedHost::CreateSpawnedCtlr(void* a1)
{
    SpawnedCtlr* obj = (SpawnedCtlr*)Object_DispatchCommandFour(0x40);
    if (obj != 0)
    {
        obj->FUN_00c32d80();
        *(void* volatile*)obj = &DAT_010becbc;
    }
    else
    {
        obj = 0;
    }
    this->FUN_00c32de0(obj, a1);
    return obj;
}

#include "../../../../include/NiFloatInterpolator.h"
#include "../../../../include/NiPSysModifierFloatCtlr.h"

// @fnv 0x00c32da0
NiInterpolator* NiPSysModifierFloatCtlr::GetInterpolatorAtIndex(unsigned short index)
{
    float value;
    GetValue(&value);
    return new NiFloatInterpolator(value);
}
