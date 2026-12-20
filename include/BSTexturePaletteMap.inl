#include "BSTexturePalette.h"
#include "NiTexture.h"
#include "../src/gamebryo2.2/corelibs/nimain/bstexturepalette_maps.h"

extern "C" int __cdecl tolower(int);

TextureCacheMap* BSTexturePalette_pTexMapA = nullptr; // 0x011f4464

// Hashes the lowercased characters of str (stopping before a trailing 3-character extension after a dot) and returns the hash modulo 713.
// @fnv 0x00a61530
// src: COMMUNITY 0x00a61530
// pdb: BSTexMap::KeyToHashIndex | BSTexturePalette.obj | retail, call graph, high
// pdb params: apName
// pdb locals: ihash, c1
unsigned int BSTexturePalette_GetContainerNumber(const char* apName)
{
    unsigned int hash = 0;
    while (*apName)
    {
        int c = tolower(*apName);
        ++apName;
        if (c == '.' && !apName[3])
            break;
        hash = hash * 33u + c;
    }
    return hash % 713u;
}

// @fnv 0x00a614d0
// src: COMMUNITY 0x00a614d0
// pdb: BSTexMap::KeysEqual | BSTexturePalette.obj | retail, object-file run extension, low
// pdb params: apName1, apName2
// pdb locals: c2, c1
bool __cdecl BSTexturePalette_ArePathsEqual(const char* a, const char* b)
{
    while (*a != 0)
    {
        int c1 = tolower(*a++);
        int c2 = tolower(*b++);
        if (c1 == '.')
        {
            if (c2 != c1)
            {
                return false;
            }
            if (a[3] == 0)
            {
                break;
            }
        }
        else if (c1 != c2)
        {
            return false;
        }
    }
    return true;
}

// @fnv 0x00a61920
bool TextureCacheMap::BSTexMap_GetAt(unsigned index, const char* name, NiTexture** out)
{
    for (auto* item = pElement[index]; item; item = item->pNext)
    {
        NiTexture* texture = item->spTexture;
        if (BSTexturePalette_ArePathsEqual(name, texture->GetPath().m_kHandle + item->sNameBaseOffset))
        {
            NiTexture* old = *out;
            if (old != texture)
            {
                if (old && !_InterlockedDecrement(reinterpret_cast<volatile long*>(&old->m_uiRefCount)))
                    old->DeleteThis();
                *out = texture;
                _InterlockedIncrement(reinterpret_cast<volatile long*>(&texture->m_uiRefCount));
            }
            return true;
        }
    }
    return false;
}
