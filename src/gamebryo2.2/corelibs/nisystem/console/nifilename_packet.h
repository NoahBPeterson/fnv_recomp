#pragma once

// B006B0 is a directory search initializer, not a NiFilename constructor.
class FileNameComponents
{
  public:
    char m_acFolderPath[256];
    char m_acDriveLetter[3];
    char m_acExtension[256];
    char m_acBaseName[256];
    char m_acDirectoryComponent[256];
    int SetFullPath(const char*);
};
