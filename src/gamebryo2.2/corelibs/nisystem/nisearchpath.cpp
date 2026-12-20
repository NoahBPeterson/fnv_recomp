
// src/gamebryo2.2/corelibs/nisystem/nisearchpath.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nisystem/nisearchpath.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/MemoryManager.h"
#include "../../../../include/NiSearchPath.h"
#include "../../../../include/NiFilename.h"
#include "../../../../include/NiPath.h"
#include <string.h>

// @fnv 0x00aa24d0
NiSearchPath::NiSearchPath() : m_uiNextPath(0)
{
    m_acFilePath[0] = 0;
    m_acReferencePath[0] = 0;
}

// @fnv 0x00aa2500
// src: XBOX_PDB 0x00aa2500
void NiSearchPath::Reset_00aa2500()
{
    m_uiNextPath = 0;
}

// Copies pcFilePath into the buffer at offset 8 and standardizes it, or clears that buffer when pcFilePath is null or empty.
// @fnv 0x00aa2540
void NiSearchPath::SetPath(const char* pcFilePath)
{
    if (pcFilePath && *pcFilePath)
    {
        ::strncpy_s(m_acFilePath, 0x104, pcFilePath, 0x103);
        NiPath_Standardize(m_acFilePath);
    }
    else
    {
        m_acFilePath[0] = 0;
    }
}

// 011F6120 is BSS; case four tests and reads the same fallback path.
char NiSearchFallbackPath[260]{};
// Builds a full path from the stored path and search-path mode, writes it to pcPath, standardizes it, and advances the mode counter.
// @fnv 0x00aa2580
bool NiSearchPath::ResolveSearchPath(char* pcOutPath, unsigned int uiOutLen)
{
    NiFilename kFullPath(m_acFilePath);
    switch (m_uiNextPath)
    {
    case 0:
        break;
    case 1:
        kFullPath.SetDrive("");
        kFullPath.SetDir("");
        break;
    case 2: {
        kFullPath.SetDrive("");
        kFullPath.SetDir(m_acReferencePath);
        NiFilename inputURL(m_acFilePath);
        kFullPath.SetPlatformSubDir(inputURL.GetDir());
    }
    break;
    case 3:
        kFullPath.SetDrive("");
        kFullPath.SetDir(m_acReferencePath);
        kFullPath.SetPlatformSubDir("");
        break;
    case 4:
        if (NiSearchFallbackPath[0] == 0)
            return false;
        kFullPath.SetDrive("");
        kFullPath.SetDir(NiSearchFallbackPath);
        break;
    default:
        return false;
    }
    kFullPath.GetFullPath(pcOutPath, uiOutLen);
    NiPath_Standardize(pcOutPath);
    m_uiNextPath++;
    return true;
}

extern MemoryManager g_memoryManager;
void NiSearchPath::operator delete(void* p)
{
    g_memoryManager.Deallocate(p);
}
// The scalar deleting destructor at 00AA2510 uses the class deallocator.
// @fnv 0x00aa24f0
NiSearchPath::~NiSearchPath()
{}
