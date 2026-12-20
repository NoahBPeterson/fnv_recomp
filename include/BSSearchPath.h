#pragma once

#include "NiSearchPath.h"

// pdb: class BSSearchPath, size 0x210, bases: NiSearchPath, 0 members
class BSSearchPath : public NiSearchPath
{
public:
    ~BSSearchPath() override;
    bool ResolveSearchPath(char* pcPath, unsigned int uiStringLen) override;
    virtual bool Access_00b013e0(char* apFile);

    static void* operator new(size_t uiSize) noexcept;
};

NiSearchPath* __cdecl BSSearchPath_GetBSSearchPath();
void __cdecl BSSearchPath_InitCallback();
