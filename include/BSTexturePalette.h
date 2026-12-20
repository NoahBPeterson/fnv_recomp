#pragma once

class BSFileEntry;
class NiTexture;
template<class T> class NiPointer;

class TextureFileEntrySetter
{
  public:
    static BSFileEntry* __cdecl FindEntryForTexture(const NiTexture*);
    static void __cdecl SetTexture(NiTexture*, const BSFileEntry*);
};

// A61B90 owns the replacement: an inactive palette preserves the output;
// an active lookup releases the previous value even on a miss.
bool __cdecl FindTextureByPath(const char* path, NiTexture** output);
// 43C4C0 takes an archive entry, not a path. Always clear the caller's old reference.
void __cdecl FindTextureByEntry(const BSFileEntry* entry, NiPointer<NiTexture>& texture);
bool __cdecl BSTexturePalette_RemoveTexture(const void* texture);
bool __cdecl BSTexturePalette_RemoveTexture_0(const char* path);
extern int BSTexturePalette_MaxTexturesToPurge;
