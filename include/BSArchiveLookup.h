#pragma once

#include "ARCHIVE_TYPE_INDEX.h"
#include "ARCHIVE_TYPE.h"

class Archive;
class BSFile;
class BSFileEntry;

struct FileNameHash
{
    unsigned char cLast, cSecondToLast, cLength, cFirst;
    unsigned int uiCRC;
    int Compare(FileNameHash* rhs);
    static void __cdecl CreateDirectoryAndFileHashes(const char*, FileNameHash&, FileNameHash&);
};
typedef char FileNameHashSize[sizeof(FileNameHash) == 8 ? 1 : -1];

class ArchiveManager
{
  public:
    static BSFile* GetFile(const char*, unsigned int, unsigned int);
    static BSFileEntry* __cdecl FindFileEntry(ARCHIVE_TYPE_INDEX, FileNameHash&, FileNameHash&, const char*);
    static Archive* FindArchiveForFileEntry(BSFileEntry*, ARCHIVE_TYPE);
};

bool __cdecl CleanPath(const char*, char*, unsigned int);
