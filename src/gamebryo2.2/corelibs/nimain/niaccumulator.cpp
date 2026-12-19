// src/gamebryo2.2/corelibs/nimain/niaccumulator.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nimain/niaccumulator.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiAccumulator.h"

// @fnv 0x00aa0b00
// src: COMMUNITY 0x00aa0b00
const NiRTTI* NiAccumulator::GetRTTI() const
{
    return &ms_kRTTI;
}

void __cdecl _delete(void*, unsigned int);
extern int DAT_010a2304;
// Sets the vtable to DAT_010a2304, runs the NiRefObject destructor, and frees this with _delete when a1 has bit 0 set.
// Preserve the scalar deleting destructor's register ABI without a synthetic class member.
// @fnv 0x00aa0b10
void* __fastcall DestroyAccumulator(NiAccumulator* self, void*, unsigned int auiFlags)
{
    *(void**)self = (void*)&DAT_010a2304;
    self->NiRefObject::~NiRefObject();
    if (auiFlags & 1)
        _delete(self, 12);
    return self;
}
