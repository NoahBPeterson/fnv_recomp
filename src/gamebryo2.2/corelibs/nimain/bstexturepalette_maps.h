#pragma once
#include <stddef.h>

class BSFileEntry;
class NiTexture;
class NiNode;
template <class T> class NiPointer;
struct TexMapIter;
struct TexPtr;

class BSTexMapItem
{
  public:
    NiTexture* spTexture;
    const BSFileEntry* pFileEntry;
    BSTexMapItem* pNext;
    unsigned short sPriority;
    short sNameBaseOffset;

    BSTexMapItem(NiTexture* texture, BSTexMapItem* next);
    ~BSTexMapItem();
};

class TextureCacheMap
{
  public:
    static constexpr unsigned PriorityCount = 7;
    static constexpr unsigned BucketCount = 713;
    BSTexMapItem* pElement[BucketCount];
    unsigned int iCount;

    TextureCacheMap();
    ~TextureCacheMap() { BSTexMap_RemoveAll(); }
    BSTexMapItem* FindOrInsertTexture(NiTexture*);
    bool BSTexMap_GetAt(unsigned int index, const char* name, NiTexture** out);
    void BSTexMap_Remove(BSTexMapItem* item);
    void BSTexMap_RemoveAll();
    bool BSTexMap_GetNext(TexMapIter& it, TexPtr& value);
    bool First(TexMapIter& it);
};

class BSFileEntryMap
{
    struct Node
    {
        BSTexMapItem* value;
        Node* next;
    };
    static constexpr unsigned BucketCount = 1001;
    Node* buckets[BucketCount]{};
    unsigned int count = 0;

    static unsigned Index(const BSFileEntry* entry)
    {
        return (reinterpret_cast<size_t>(entry) >> 4) % BucketCount;
    }

  public:
    ~BSFileEntryMap() { BSEntryMap_RemoveAll(); }
    void BSEntryMap_GetAt(NiNode*, NiPointer<NiNode>&);
    void SetAt(const BSFileEntry*, BSTexMapItem*);
    BSTexMapItem* BSEntryMap_Remove(const BSFileEntry*);
    void BSEntryMap_RemoveAll();
};

static_assert(sizeof(BSTexMapItem) == (sizeof(void*) == 4 ? 0x10 : 0x20), "Texture entry layout");
static_assert(sizeof(TextureCacheMap) == (sizeof(void*) == 4 ? 0xb28 : 0x1650), "Texture buckets and count");
static_assert(sizeof(BSFileEntryMap) == (sizeof(void*) == 4 ? 0xfa8 : 0x1f50), "File buckets and count");

extern BSFileEntryMap* DAT_011f4468;
extern TextureCacheMap* BSTexturePalette_pTexMapA;
extern unsigned char DAT_011f4461;

unsigned int __cdecl GetPathHash(const char*, bool);
unsigned int __cdecl BSTexturePalette_GetContainerNumber(const char*);
bool __cdecl BSTexturePalette_ArePathsEqual(const char*, const char*);
BSTexMapItem* __cdecl BSTexturePalette_GetItemFor(const void*);
bool __cdecl BSTexturePalette_GetFirstPos(TexMapIter& arIterator);
void __cdecl BSTexturePalette_RemoveAll();
