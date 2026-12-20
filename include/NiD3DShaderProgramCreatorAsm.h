#pragma once

#include "NiD3DShaderProgramCreator.h"

// pdb: class NiD3DShaderProgramCreatorAsm, size 0x10 (here 0x4), bases: NiD3DShaderProgramCreator, 3 members
class NiD3DShaderProgramCreatorAsm : public NiD3DShaderProgramCreator
{
public:
    virtual ~NiD3DShaderProgramCreatorAsm();
    using NiD3DShaderProgramCreator::Recreate;
    virtual bool Recreate(NiD3DPixelShader* pkPixelShader);
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
};
