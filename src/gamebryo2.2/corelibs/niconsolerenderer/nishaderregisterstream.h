#pragma once

#include "../../../../include/NiDX9ShaderDeclaration.h"

// PC 0x00e76320. The register number passed to SetEntryAlt does not
// populate the first word; it stays zero. Offsets are assigned on rebuild.
class NiD3DShaderRegisterEntry : public NiMemObject
{
public:
    NiD3DShaderRegisterEntry();

    bool Active() const
    {
        return input != NiShaderDeclaration::SHADERPARAM_INVALID &&
               type != NiShaderDeclaration::SPTYPE_NONE;
    }

    unsigned int reserved;
    unsigned int offset;
    NiShaderDeclaration::ShaderParameter input;
    NiShaderDeclaration::ShaderParameterType type;
    NiShaderDeclaration::ShaderParameterTesselator tessellator;
    NiShaderDeclaration::ShaderParameterUsage usage;
    unsigned int usageIndex;
};

// PC 0x00e78bd0. The declaration owns the entry arrays separately.
class NiD3DShaderDeclaration__ShaderRegisterStream : public NiMemObject
{
public:
    NiD3DShaderDeclaration__ShaderRegisterStream();

    bool active;
    unsigned int reserved;
    NiD3DShaderRegisterEntry* entries;
    unsigned int stride;
};
