
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "NiShaderRTTI.h"
#include "../../../../include/NiD3DShader.h"
#include "../../../../include/NiD3DShaderConstantMap.h"

extern "C" void __cdecl FUN_00e87690();
extern "C" void __cdecl __Dummy_00b6fef0(NiD3DShaderConstantMap* p, unsigned int flags);

// Calls FUN_00e87690, then if bit 0 of flags is set calls __Dummy_00b6fef0 on this with 0x44, and returns this.
// @fnv 0x00b7e410
void* __thiscall NiD3DShaderConstantMap::Destroy(unsigned int flags)
{
    FUN_00e87690();
    if (flags & 1)
    {
        __Dummy_00b6fef0(this, 0x44);
    }
    return this;
}

class NiD3DPass;
extern NiD3DPass* DAT_0126f74c;

// @fnv 0x00e80610
void __thiscall NiD3DShader::ResetPasses()
{
    DAT_0126f74c = 0;
    m_uiCurrentPass = 0;
}


// @fnv 0x00e7c680
// src: COMMUNITY 0x00e7c680
const NiRTTI* NiD3DShader::GetRTTI() const
{
    return &NiShaderTypes::NiD3DShader;
}

void __cdecl _delete(void*, unsigned int);
// @fnv 0x00e7c690
void* NiD3DShader::DestroyIfFlagged(unsigned int flags)
{
    FUN_00e806c0();
    if (flags & 1)
        _delete(this, 0x3c);
    return this;
}
