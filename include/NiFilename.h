#pragma once
#include <stddef.h>
#include "NiLayoutCheck.h"

// pdb: class NiFilename, size 0x403, 5 members
class NiFilename
{
public:
    union
    {
        char m_acDir[256];
        char m_acFolderPath[256];
    };
    union
    {
        char m_acDrive[3];
        char m_acDriveLetter[3];
    };
    union
    {
        char m_acExt[256];
        char m_acExtension[256];
    };
    union
    {
        char m_acFname[256];
        char m_acBaseName[256];
    };
    union
    {
        char m_acSubDir[256];
        char m_acPlatformSubDir[256];
    };

    NiFilename() {}
    NiFilename(const char* pcFullPath);
    bool BuildFullPath(char* output, unsigned capacity) const;
    bool GetFullPath(char* output, unsigned capacity) const;
    void SetDrive(const char* drive);
    void SetDir(const char* directory);
    void SetPlatformSubDir(const char* directory);
    const char* GetDir() const { return m_acFolderPath; }

    const char* GetExt() const
    {
        return m_acExt;
    }
};

FNV_NI_LAYOUT_CHECK(NiFilenameSize, sizeof(NiFilename), 0x403, 0x403);
FNV_NI_LAYOUT_CHECK(NiFilenameDrive, offsetof(NiFilename, m_acDrive), 0x100, 0x100);
FNV_NI_LAYOUT_CHECK(NiFilenameExtension, offsetof(NiFilename, m_acExt), 0x103, 0x103);
FNV_NI_LAYOUT_CHECK(NiFilenameBase, offsetof(NiFilename, m_acBaseName), 0x203, 0x203);
FNV_NI_LAYOUT_CHECK(NiFilenamePlatform, offsetof(NiFilename, m_acPlatformSubDir), 0x303, 0x303);
