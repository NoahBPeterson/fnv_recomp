#pragma once
#include <stddef.h>
#include "NiLayoutCheck.h"

// pdb: class NiSearchPath, size 0x210, 3 members
class NiSearchPath
{
public:
    NiSearchPath();
    virtual ~NiSearchPath();
    virtual void Reset_00aa2500();
    virtual bool ResolveSearchPath(char* pcPath, unsigned int uiStringLen);

    unsigned int m_uiNextPath; // src: XBOX_RETAIL_PDB +0x4 (old: m_uiSearchPathValue)
    char m_acFilePath[260]; // src: XBOX_RETAIL_PDB +0x8 (old: m_acFilePathBuffer)
    char m_acReferencePath[260]; // src: XBOX_RETAIL_PDB +0x10c (old: m_acResolvedPath)

    void SetPath(const char* pcFilePath);
    static void operator delete(void* p);
};

FNV_NI_LAYOUT_CHECK(NiSearchPathSize, sizeof(NiSearchPath), 0x210, 0x218);
FNV_NI_LAYOUT_CHECK(NiSearchPathMode, offsetof(NiSearchPath, m_uiNextPath), 4, 8);
FNV_NI_LAYOUT_CHECK(NiSearchPathFile, offsetof(NiSearchPath, m_acFilePath), 8, 12);
FNV_NI_LAYOUT_CHECK(NiSearchPathReference, offsetof(NiSearchPath, m_acReferencePath), 0x10c, 0x110);

extern char NiSearchFallbackPath[260];
using NiSearchPathFactory = NiSearchPath* (__cdecl*)();
void __cdecl NiSearchPath_SetSearchPathCreateCallback(NiSearchPathFactory factory);
