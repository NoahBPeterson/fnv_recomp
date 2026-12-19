// gamebryo2.2/corelibs/nimain/bstexturepalette_decls.h: declares FileNameHash, ArchiveManager, TextureFileEntrySetter and more
#ifndef FNV_BSTEXTUREPALETTE_DECLS_H
#define FNV_BSTEXTUREPALETTE_DECLS_H

#include "layout_support.h"
#include "../../../../include/ARCHIVE_TYPE_INDEX.h"

#include "../../../../include/NiTexture.h"
#include "../../../../include/MemoryManager.h"
#include "../../../../include/RecursiveSpinLock.h"

class BSFileEntry;

class FileNameHash
{
  public:
    unsigned char cLast, cSecondToLast, cLength, cFirst;
    unsigned int uiCRC;
    static void __cdecl CreateDirectoryAndFileHashes(const char*, FileNameHash&, FileNameHash&);
};
FNV_STATIC_ASSERT(sizeof(FileNameHash) == 8);

// Archive type one is the texture archive group.
// pdb: class ArchiveManager, size 0x1, 0 members
class ArchiveManager
{
  public:
    static BSFileEntry* __cdecl FindFileEntry(ARCHIVE_TYPE_INDEX, FileNameHash&, FileNameHash&, const char*);
};

class TextureFileEntrySetter
{
  public:
    static BSFileEntry* __cdecl FindEntryForTexture(const NiTexture*);
    static void __cdecl SetTexture(NiTexture*, const BSFileEntry*);
};
bool __cdecl CleanPath(const char*, char*, unsigned int);

#include "bstexturepalette_maps.h"
extern RecursiveSpinLock g_spinLock;
unsigned int __cdecl GetTextureSizeLevel(NiTexture*);
#endif
