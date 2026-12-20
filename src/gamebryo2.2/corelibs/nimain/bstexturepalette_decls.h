// gamebryo2.2/corelibs/nimain/bstexturepalette_decls.h: declares FileNameHash, ArchiveManager, TextureFileEntrySetter and more
#ifndef FNV_BSTEXTUREPALETTE_DECLS_H
#define FNV_BSTEXTUREPALETTE_DECLS_H

#include "layout_support.h"
#include "../../../../include/ARCHIVE_TYPE_INDEX.h"

#include "../../../../include/NiTexture.h"
#include "../../../../include/MemoryManager.h"
#include "../../../../include/RecursiveSpinLock.h"

#include "../../../../include/BSArchiveLookup.h"
#include "../../../../include/BSTexturePalette.h"

#include "bstexturepalette_maps.h"
extern RecursiveSpinLock g_spinLock;
unsigned int __cdecl GetTextureSizeLevel(NiTexture*);
#endif
