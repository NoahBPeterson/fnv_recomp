#include "BSTexturePalette.h"
#include "NiTexture.h"
#include "../src/gamebryo2.2/corelibs/nimain/bstexturepalette_maps.h"
#include "RecursiveSpinLock.h"

extern RecursiveSpinLock g_spinLock; // 011F4480
BSFileEntryMap* DAT_011f4468 = nullptr;

// Locks the spin lock, hashes the path suffix, releases any existing texture in ppTex, and probes up to 7 map slots for a matching texture.
// @fnv 0x00a61b90
// pdb: BSTexturePalette::GetTexture | BSTexturePalette.obj | retail, call graph, medium
// pdb params: apEntry, arTexture
bool __cdecl FindTextureByPath(const char* path, NiTexture** ppTex)
{
    bool found = false;
    if (DAT_011f4468 != 0)
    {
        g_spinLock.Lock(0);
        unsigned int offset = GetPathHash(path, true);
        const char* name = path + offset;
        unsigned int hash = BSTexturePalette_GetContainerNumber(path + offset);
        NiTexture* pOldTexture = *ppTex;
        if (pOldTexture)
        {
            if (_InterlockedDecrement((volatile long*)&pOldTexture->m_uiRefCount) == 0)
                pOldTexture->DeleteThis();
            *ppTex = 0;
        }
        for (unsigned i = TextureCacheMap::PriorityCount; i && !found; --i)
            found = BSTexturePalette_pTexMapA[i - 1].BSTexMap_GetAt(hash, name, ppTex);
        g_spinLock.Unlock();
    }
    return found;
}
