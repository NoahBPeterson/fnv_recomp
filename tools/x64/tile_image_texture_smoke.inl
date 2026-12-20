// Exercise the production conversion, lookup, ownership and memory context.
// Only file access, renderer creation/registration and UI services are recorded.
#include "TileImage.h"
#include "NiSourceTexture.h"
#include "AutoMemContext.h"
#include "BSShaderTextureDefaults.h"
#include "src/bssystem/filefinder_filefinder_decls.h"
#include "fnv_native_string_table.inl"

namespace FnvGame {
struct MissingImageSetting {
    const char* GetString() const { return "Data\\Textures\\Interface\\Shared\\missing_image.dds"; }
} Value_011d33f0;
}
static unsigned tileErrors, pathChecks, creates, registered;
static bool pathExists, fileExists;
static NiSourceTexture* createdTexture;
static const char* expectedPath;
struct TileimageInterfaceView { static float GetInterfaceFloat() { return 1.0f; } };
namespace fnv_00a1fa20 {
struct TileimageInterfaceView {
    static void __cdecl PrintDebugMessage(const char*, ...) { ++tileErrors; }
};
}
#include "tile_texture_bodies.inl"

FileFinder* g_fileFinder;
FileFinder::FILE_LOCATION FileFinder::GetFileLocation(char* name, char* out, unsigned flags, unsigned mask)
{
    ++pathChecks;
    assert(mask == ~0u);
    if (flags == 6) {
        assert(out == name);
        return pathExists ? HARDDRIVE : NOTFOUND;
    }
    assert(!flags && !out && !std::strcmp(name, expectedPath));
    return fileExists ? HARDDRIVE : NOTFOUND;
}

NiSourceTexture* NiSourceTexture::Create(const NiFixedString& path, NiTexture::TextureFormatPreferences& prefs,
                                         bool first, bool second)
{
    assert(FnvMemory::Context() == 13 && &prefs == &DAT_011a9598 && first && !second);
    assert(!std::strcmp(path.m_kHandle, expectedPath));
    ++creates;
    return createdTexture;
}

void __cdecl TextureFileEntrySetter::SetTexture(NiTexture* texture, const BSFileEntry* entry)
{
    assert(texture == createdTexture && !entry && FnvMemory::Context() == 13);
    ++registered;
}

static void CheckTileTextures(TextureCacheMap& map, NiTexture* low)
{
    FileFinder files;
    g_fileFinder = &files;
    Storage<NiSourceTexture> storage;
    NiTexture* created = storage.get();
    created->IncRefCount();
    NiPointer<NiTexture> out;
    float scale = 9.f;
    const int context = FnvMemory::Context();
    TileImage::AddToTesTextures(nullptr, scale, out, 0.f, low);
    TileImage::AddToTesTextures("", scale, out, 0.f, nullptr);
    assert(out.m_pObject == low && low->GetRefCount() == 2 && scale == 9.f && !pathChecks);
    out = nullptr;
    map.FindOrInsertTexture(low);
    TileImage::AddToTesTextures("env\\sky.dds", scale, out, 0.f, nullptr);
    assert(out.m_pObject == low && scale == 1.f && !pathChecks && !creates);
    assert(BSTexturePalette_RemoveTexture_0("env\\sky.dds"));
    assert(low->GetRefCount() == 2);
    expectedPath = FnvGame::Value_011d33f0.GetString();
    TileImage::AddToTesTextures("missing.dds", scale, out, 0.f, nullptr);
    assert(!out.m_pObject && low->GetRefCount() == 1 && !creates && pathChecks == 2);
    fileExists = true;
    createdTexture = storage.get();
    TileImage::AddToTesTextures("missing.dds", scale, out, 0.f, nullptr);
    assert(out.m_pObject == created && created->GetRefCount() == 2 && registered == 1 && creates == 1);
    pathExists = true;
    expectedPath = "Data\\Textures\\Loading\\load_01.dds";
    TileImage::AddToTesTextures("Loading\\load_01.dds", scale, out, 0.f, nullptr);
    assert(out.m_pObject == created && created->GetRefCount() == 2 && registered == 1 && creates == 2);
    createdTexture = nullptr;
    expectedPath = "Data\\Textures\\bad.dds";
    TileImage::AddToTesTextures("bad.dds", scale, out, 0.f, nullptr);
    assert(!out.m_pObject && created->GetRefCount() == 1 && registered == 1 && creates == 3);
    assert(tileErrors == 1 && pathChecks == 8 && FnvMemory::Context() == context);
    g_fileFinder = nullptr;
    NiGlobalStringTable_FreeUnusedStrings();
    std::puts("Win32 TileImage cached input, palette, fallback, creation, loading exclusion and failure passed");
}
