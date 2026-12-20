
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiD3DShaderProgram.h"
#include "../../../../include/NiD3DShaderProgramFactory.h"

extern "C" void __cdecl _delete(void*, unsigned int);


// Calls FUN_00e89840, then deletes this with size 0x2c when flags has bit 1 set, and returns this.
// @fnv 0x00e898a0
void* NiD3DShaderProgram::DestroyIfFlagged(unsigned int flags)
{
    UpdateFields_00e89840();
    if (flags & 1)
        _delete(this, 0x2c);
    return this;
}

void __cdecl _NiFreeAlias(void*);
extern int DAT_010f119c;
struct S
{
    void SetVtableAndProcessState_00e971d0();
    void RemoveDeviceAndClearShader();
};
struct ComObj
{
    virtual void F0();
    virtual void F1();
    virtual void __stdcall Release();
};
// Sets the vtable, frees the two pointers at offsets 0x3C and 0x40, releases and clears the ComObj at 0x44, then calls FUN_00e89b70.
// @fnv 0x00e971d0
// src: GUESS 0x00e971d0 (confidence: low)
void S::SetVtableAndProcessState_00e971d0()
{
    void* v1 = *(void**)((char*)this + 0x3C);
    *(void**)this = (void*)&DAT_010f119c;
    _NiFreeAlias(v1);
    _NiFreeAlias(*(void**)((char*)this + 0x40));
    ComObj* p = *(ComObj**)((char*)this + 0x44);
    if (p)
    {
        p->Release();
        *(ComObj**)((char*)this + 0x44) = 0;
    }
    RemoveDeviceAndClearShader();
}

extern int DAT_010ef87c;

struct FUN_00e69970_class
{
    void __thiscall ClearShader(void* a);
};

// Sets the vtable, removes this vertex shader from the map, calls FUN_00e69970 when offset 0x34 is nonzero using the pointer at 0x24, then calls FUN_00e89840.
// @fnv 0x00e89b70
// src: GUESS 0x00e89b70 (confidence: medium)
// pdb: NiD3DPass::SetName | ShadowLightShader.obj | debug, object-file run extension, low
// pdb params: pcName
__declspec(noinline) void S::RemoveDeviceAndClearShader()
{
    char* self = (char*)this;
    *(void**)self = (void*)&DAT_010ef87c;
    NiD3DShaderProgramFactory::ReleaseVertexShader(reinterpret_cast<NiD3DVertexShader*>(this));
    if (*(void**)(self + 0x34) != 0)
    {
        ((FUN_00e69970_class*)*(void**)(self + 0x24))->ClearShader(this);
    }
    ((NiD3DShaderProgram*)this)->UpdateFields_00e89840();
}
