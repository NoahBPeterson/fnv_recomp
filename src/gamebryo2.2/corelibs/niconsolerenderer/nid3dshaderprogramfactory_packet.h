// gamebryo2.2/corelibs/niconsolerenderer/nid3dshaderprogramfactory_packet.h: declares NiD3DShaderProgramFactory, DirectoryEntry
#pragma once

#include "../../../../include/NiD3DShaderProgramFactory.h"
struct DirectoryEntry
{
    DirectoryEntry* next;
    unsigned int unused;
    const char* value;
};
