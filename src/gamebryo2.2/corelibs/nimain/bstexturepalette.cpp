// gamebryo2.2/corelibs/nimain/bstexturepalette.cpp: TextureFileEntrySetter, TexMap (6 functions)

#include "bstexturepalette_decls.h"

#pragma optimize("", off)

// Builds an archive key from the texture's path and hashes, then looks up the matching BSFileEntry in the textures archive.
// @fnv 0x00c5d560
// pdb: BSTexturePalette::FindEntryForTexture | BSMain.obj | debug, object-file run extension, low
// pdb params: apTex
// pdb locals: pentry, ppathA, dirHash, pname, fileHash
BSFileEntry* __cdecl TextureFileEntrySetter::FindEntryForTexture(const NiTexture* texture)
{
    struct ArchiveKey
    {
        FileNameHash directoryHash;
        const char* texturePath;
        FileNameHash fileHash;
    } archiveKey;
    char path[260];
    {
        struct TextureEntryResolution
        {
            const NiFixedString* name;
            const char* handle;
            BSFileEntry* entry;
        } lookupResult;
        lookupResult.name = &texture->GetPath();
        lookupResult.handle = lookupResult.name->m_kHandle;
        archiveKey.texturePath = lookupResult.handle;
        CleanPath(archiveKey.texturePath, path, sizeof(path));
        FileNameHash::CreateDirectoryAndFileHashes(path, archiveKey.directoryHash, archiveKey.fileHash);
        lookupResult.entry =
            ArchiveManager::FindFileEntry(ARCHIVE_TYPE_INDEX_TEXTURES, archiveKey.directoryHash, archiveKey.fileHash, path);
        return lookupResult.entry;
    }
}

#pragma optimize("", on)

// Locks the spin lock, looks up the texture's priority bucket, stores the priority on the item and registers the file entry if the item has none.
// @fnv 0x00a61c50
// pdb: BSTexturePalette::SetTexture | BSTexturePalette.obj | retail, call graph (shared callers), high
// pdb params: apTex, apEntry
// pdb locals: pitem
void __cdecl TextureFileEntrySetter::SetTexture(NiTexture* apTex, const BSFileEntry* apEntry)
{
    if (DAT_011f4468)
    {
        g_spinLock.Lock(0);
        unsigned int priority = GetTextureSizeLevel(apTex);
        BSTexMapItem* item = BSTexturePalette_pTexMapA[priority].FindOrInsertTexture(apTex);
        item->sPriority = (unsigned short)priority;
        if (!item->pFileEntry)
        {
            if (!apEntry)
                apEntry = FindEntryForTexture(apTex);
            if (apEntry)
                DAT_011f4468->SetAt(apEntry, item);
        }
        g_spinLock.Unlock();
    }
}


// @fnv 0x00a61f30
// src: COMMUNITY 0x00a61f30
// pdb: BSTexturePalette::RemoveTexture | BSTexturePalette.obj | retail, call graph, high
// pdb params: apTexture
// pdb locals: bres, pitem
bool BSTexturePalette_RemoveTexture(const void* apTexture)
{
    bool bres = false;
    if (DAT_011f4468)
    {
        g_spinLock.Lock(0);
        BSTexMapItem* pitem = BSTexturePalette_GetItemFor(apTexture);
        if (pitem)
        {
            if (pitem->pFileEntry)
                DAT_011f4468->BSEntryMap_Remove(pitem->pFileEntry);
            BSTexturePalette_pTexMapA[pitem->sPriority].BSTexMap_Remove(pitem);
            bres = true;
        }
        g_spinLock.Unlock();
    }
    return bres;
}

BSTexMapItem::BSTexMapItem(NiTexture* texture, BSTexMapItem* next)
    : spTexture(texture), pFileEntry(nullptr), pNext(next), sPriority(0), sNameBaseOffset(0)
{
    InterlockedIncrement(reinterpret_cast<volatile long*>(&texture->m_uiRefCount));
}

BSTexMapItem::~BSTexMapItem()
{
    if (spTexture && !InterlockedDecrement(reinterpret_cast<volatile long*>(&spTexture->m_uiRefCount)))
        spTexture->DeleteThis();
}

// Looks up a texture by its path in a hash bucket, returning the matching item or inserting a new one and incrementing the count.
// @fnv 0x00a617c0
// pdb: BSTexMap::SetAt | BSTexturePalette.obj | retail, object-file run extension, low
// pdb params: apValue
// pdb locals: ioffset, pitem, iindex, pname
BSTexMapItem* TextureCacheMap::FindOrInsertTexture(NiTexture* apTex)
{
    const char* path = apTex->GetPath().m_kHandle;
    unsigned int offset = GetPathHash(path, true);
    path += offset;
    unsigned int hash = BSTexturePalette_GetContainerNumber(path);

    for (BSTexMapItem* item = pElement[hash]; item; item = item->pNext)
    {
        const char* otherPath = item->spTexture->GetPath().m_kHandle +
                                item->sNameBaseOffset;
        if (BSTexturePalette_ArePathsEqual(path, otherPath))
            return item;
    }

    BSTexMapItem* pitem = new BSTexMapItem(apTex, pElement[hash]);
    pitem->sNameBaseOffset = (short)offset;
    pElement[hash] = pitem;
    ++iCount;
    return pitem;
}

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
            if (InterlockedDecrement((volatile long*)&pOldTexture->m_uiRefCount) == 0)
                pOldTexture->DeleteThis();
            *ppTex = 0;
        }
        for (unsigned i = TextureCacheMap::PriorityCount; i && !found; --i)
            found = BSTexturePalette_pTexMapA[i - 1].BSTexMap_GetAt(hash, name, ppTex);
        g_spinLock.Unlock();
    }
    return found;
}

struct TexMapIter
{
    BSTexMapItem* pItem;
    unsigned int uiBucket;
    unsigned int uiMap;
};
struct TexPtr
{
    NiTexture* m_pObject;
};
bool TextureCacheMap::First(TexMapIter& it)
{
    it.uiBucket = 0;
    it.pItem = nullptr;
    if (iCount)
    {
        for (unsigned i = 0; i < BucketCount; ++i)
        {
            if (pElement[i])
            {
                it.uiBucket = i;
                it.pItem = pElement[i];
                it.uiMap = it.pItem->sPriority;
                break;
            }
        }
    }
    return it.pItem != nullptr;
}

extern int DAT_011a95fc;
// @fnv 0x00a619b0
__declspec(noinline) bool TextureCacheMap::BSTexMap_GetNext(TexMapIter& arIterator, TexPtr& arValue)
{
    if (arIterator.pItem)
    {
        NiTexture* p = arIterator.pItem->spTexture;
        if (arValue.m_pObject != p)
        {
            if (arValue.m_pObject && !InterlockedDecrement((volatile long*)&arValue.m_pObject->m_uiRefCount))
                arValue.m_pObject->DeleteThis();
            arValue.m_pObject = p;
            if (arValue.m_pObject)
                InterlockedIncrement((volatile long*)&arValue.m_pObject->m_uiRefCount);
        }
        arIterator.pItem = arIterator.pItem->pNext;
        if (!arIterator.pItem)
        {
            while (++arIterator.uiBucket < BucketCount)
            {
                if (pElement[arIterator.uiBucket])
                {
                    arIterator.pItem = pElement[arIterator.uiBucket];
                    break;
                }
            }
        }
    }
    return arIterator.pItem != 0;
}

inline bool Next(TexMapIter& it, TexPtr& tex, bool cross = true)
{
    bool more = BSTexturePalette_pTexMapA[it.uiMap].BSTexMap_GetNext(it, tex);
    if (!more && cross)
    {
        while (it.uiMap-- != 0)
        {
            more = BSTexturePalette_pTexMapA[it.uiMap].First(it);
            if (more)
                break;
        }
    }
    return more;
}

// Iterates texture cache entries, removes entries whose object ref count is 2 up to a limit, then decrements the last object's ref count.
// @fnv 0x00a61cd0
// src: XBOX_PDB 0x00a61cd0
// pdb: BSTexturePalette::PurgeUnusedTextures | BSTexturePalette.obj | retail, upstream name already matches, high
// pdb locals: icurrentCount, iterator, bnext, sptex, pcurItem, icurPri
void __cdecl BSTexturePalette_PurgeUnusedTextures()
{
    if (DAT_011f4468)
    {
        g_spinLock.Lock(0);
        int removed = 0;
        DAT_011f4461 = 0;
        TexMapIter it;
        if (BSTexturePalette_GetFirstPos(it))
        {
            TexPtr tex = {0};
            bool more;
            NiTexture* last;
            do
            {
                unsigned int oldmap = it.uiMap;
                BSTexMapItem* olditem = it.pItem;
                more = Next(it, tex);
                last = tex.m_pObject;
                if (last && last->m_uiRefCount == 2)
                {
                    if (olditem->pFileEntry)
                        DAT_011f4468->BSEntryMap_Remove(olditem->pFileEntry);
                    BSTexturePalette_pTexMapA[oldmap].BSTexMap_Remove(olditem);
                    ++removed;
                }
            } while (more && removed < DAT_011a95fc);
            if (last && InterlockedDecrement((volatile long*)&last->m_uiRefCount) == 0)
                last->DeleteThis();
        }
        g_spinLock.Unlock();
    }
}
