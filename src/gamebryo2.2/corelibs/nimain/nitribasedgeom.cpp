// Geometry construction lives with its ownership and stream code in nigeometry.cpp.
#include "../../../../include/NiStream.h"
#include "nitribasedgeom_decls.h"
#pragma optimize("", off)
// @fnv 0x0051d190
// pdb: BSTextureSet::BSTextureSet | TESObjectTREE.obj | debug, upstream name already matches, high
BSTextureSet::BSTextureSet()
{
}
#pragma optimize("", on)
#pragma optimize("", off)
// @fnv 0x0051d020
void FUN_0051d020_FlagsAtAC::SetBitfield(unsigned short value, unsigned short mask, unsigned short shift)
{
    flags = (flags & ~mask) | (value << shift);
}

struct DummyClass
{
    void __thiscall FUN_0051d080_mem(unsigned char a1, int a2);
};

struct StackByte
{
    unsigned char v;
};

// @fnv 0x0051d060
// src: COMMUNITY 0x0051d060
// pdb: NiBillboardNode::SetUpdateControllers | TESObjectTREE.obj | debug, upstream name already matches, high
// pdb params: bUpdateControllers
void __fastcall NiBillboardNode_SetUpdateControllers(DummyClass* _this, StackByte aByteValue)
{
    _this->FUN_0051d080_mem(aByteValue.v, 8);
}

#include "../../../../include/NiMemObject.h"

void __fastcall FUN_0051d1c0(void* pThis);

struct Dummy_0051d160
{
    // Calls FUN_0051d1c0 on this, then frees this (0x38 bytes) via NiMemObject::operator delete when bit 0 of flags is set, returning this.
// @fnv 0x0051d160
// pdb: BSShaderTextureSet::`scalar deleting destructor' | TESObjectTREE.obj | retail, vtable slot, high
    void* __thiscall FUN_0051d160(unsigned int flags)
    {
        FUN_0051d1c0(this);
        if ((flags & 1) != 0)
        {
            NiMemObject::operator delete(this, 0x38);
        }
        return this;
    }
};

static void* (__thiscall Dummy_0051d160::*p_0051d160)(unsigned int) = &Dummy_0051d160::FUN_0051d160;
