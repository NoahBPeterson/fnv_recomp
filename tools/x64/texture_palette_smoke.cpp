// Texture/stream storage, virtual GetPath dispatch and external TileImage services are fixtures.
// Exercise the production string search, seven maps, lock, allocator and refcounts.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Requires Win32 and enabled assertions
#endif
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <intrin.h>
#define FNV64_NIPOINTER_INLINE_BODIES
#include "BSTexturePalette.h"
#include "NiPointer.h"
#include "NiStream.h"
#include "NiTexture.h"
#include "NiPersistentSrcTextureRendererData.h"
#include "BSFileEntry.h"
#include "TES.h"
#include "RecursiveSpinLock.h"
#include "src/gamebryo2.2/corelibs/nimain/bstexturepalette_maps.h"
#include "fnv_native_allocator.h"
#include "fnv_native_nirefobject.inl"

extern "C" __declspec(dllimport) unsigned long __stdcall GetCurrentThreadId();
extern "C" __declspec(dllimport) void __stdcall Sleep(unsigned long);

RecursiveSpinLock g_spinLock;
#include "BSTexturePaletteMap.inl"
#include "BSTexturePaletteLookup.inl"

#include "palette_bodies.inl"

template<class T> struct Storage
{
    alignas(T) unsigned char bytes[sizeof(T)]{};
    T* get() { return reinterpret_cast<T*>(bytes); }
};

static const NiFixedString& __fastcall TexturePath(NiTexture* self, void*)
{
    return self->NiTexture::GetPath();
}

#include "tile_image_texture_smoke.inl"
#include "local_map_texture_smoke.inl"

static void CheckEntryLookup(NiTexture* low, NiTexture* high)
{
    alignas(16) BSFileEntry files[1002]{};
    BSTexMapItem first(low, nullptr), last(high, nullptr);
    BSFileEntryMap map;
    DAT_011f4468 = &map;
    // One 1001-bucket period apart. Equal entry contents are not equal keys.
    map.SetAt(files, &first);
    map.SetAt(files + 1001, &last);
    NiPointer<NiTexture> result;
    FindTextureByEntry(files, result);
    assert(result.m_pObject == low && low->GetRefCount() == 3);
    map.BSEntryMap_GetAt(files, result);
    assert(result.m_pObject == low && low->GetRefCount() == 3);
    map.BSEntryMap_GetAt(files + 1, result);
    assert(result.m_pObject == low && low->GetRefCount() == 3);
    FindTextureByEntry(files + 1001, result);
    assert(result.m_pObject == high && low->GetRefCount() == 2 && high->GetRefCount() == 3);
    FindTextureByEntry(files + 1, result);
    assert(!result.m_pObject && high->GetRefCount() == 2);
    assert(map.BSEntryMap_Remove(files + 1001) == &last);
    FindTextureByEntry(files, result);
    assert(result.m_pObject == low);
    map.BSEntryMap_RemoveAll();
    assert(!first.pFileEntry && !last.pFileEntry);
    DAT_011f4468 = nullptr;

    Storage<NiTexture::RendererData> data;
    static_assert(offsetof(NiTexture::RendererData, DegradePriorityRange) == 0x58, "Win32 texture quality byte");
    assert(low->NiTexture_GetTextureQualityLevel() == 0);
    low->m_pkRendererData = data.get();
    data.bytes[0x5a] = 42;
    data.bytes[0x5c] = 251;
    for (unsigned quality = 0; quality < 256; ++quality)
    {
        data.bytes[0x5b] = static_cast<unsigned char>(quality);
        assert(low->NiTexture_GetTextureQualityLevel() == static_cast<int>(quality));
    }
    low->m_pkRendererData = nullptr;
    std::puts("Win32 texture archive identity, bucket collisions, miss ownership and quality byte passed");
}

int main()
{
    assert(FnvMemory::Initialize());
    CheckLocalMapHandoff();
    assert(BSTexturePalette_GetMaxTexturesToPurge() == 25);
    BSTexturePalette_SetMaxTexturesToPurge(73);
    assert(BSTexturePalette_MaxTexturesToPurge == 73);
    assert(GetPathHash("Data\\Textures\\env\\sky.dds", false) == 5);
    assert(GetPathHash("D:\\DATA\\textures\\env\\sky.dds", true) == 17);
    assert(GetPathHash("\\textures\\env\\sky.dds", true) == 10);
    assert(GetPathHash("env\\sky.dds", true) == 0);

    Storage<BSFileEntryMap> entries;
    TextureCacheMap maps[TextureCacheMap::PriorityCount];
    Storage<NiTexture> lowStorage, highStorage;
    NiTexture* low = lowStorage.get();
    NiTexture* high = highStorage.get();
    void* table[40]{};
    table[39] = reinterpret_cast<void*>(TexturePath);
    *reinterpret_cast<void***>(low) = table;
    *reinterpret_cast<void***>(high) = table;
    char lowName[] = "data\\textures\\env\\sky.dds";
    char highName[] = "Textures\\Env\\SKY.tga";
    low->m_kName.m_kHandle = lowName;
    high->m_kName.m_kHandle = highName;
    low->IncRefCount();
    high->IncRefCount();

    CheckEntryLookup(low, high);
    assert(low->GetRefCount() == 1 && high->GetRefCount() == 1);
    NiPointer<NiTexture> out = low;
    assert(!FindTextureByPath("missing.dds", &out.m_pObject));
    assert(!BSTexturePalette_RemoveTexture_0(lowName));
    assert(out.m_pObject == low && low->GetRefCount() == 2);

    DAT_011f4468 = entries.get();
    BSTexturePalette_pTexMapA = maps;
    auto* a = maps[0].FindOrInsertTexture(low);
    auto* b = maps[6].FindOrInsertTexture(high);
    b->sPriority = 6;
    assert(a == maps[0].FindOrInsertTexture(high));
    assert(maps[0].iCount == 1 && maps[6].iCount == 1);
    assert(low->GetRefCount() == 3 && high->GetRefCount() == 2);
    assert(FindTextureByPath(lowName, &out.m_pObject));
    assert(out.m_pObject == high && low->GetRefCount() == 2 && high->GetRefCount() == 3);

    Storage<NiStream> stream;
    stream.get()->GetTexture("ENV\\sky.dds", out);
    assert(out.m_pObject == high && high->GetRefCount() == 3);
    stream.get()->GetTexture("env\\sun.dds", out);
    assert(!out.m_pObject && high->GetRefCount() == 2);

    g_spinLock.Lock(nullptr);
    assert(BSTexturePalette_RemoveTexture_0("Env\\Sky.dds"));
    assert(g_spinLock.m_uiRecursionCount == 1 && g_spinLock.m_uiOwningThreadID == GetCurrentThreadId());
    g_spinLock.Unlock();
    assert(maps[6].iCount == 0 && high->GetRefCount() == 1);
    assert(FindTextureByPath(highName, &out.m_pObject));
    assert(out.m_pObject == low && low->GetRefCount() == 3);
    assert(BSTexturePalette_RemoveTexture_0(lowName));
    assert(!BSTexturePalette_RemoveTexture_0(lowName));
    assert(!maps[0].iCount && low->GetRefCount() == 2);
    assert(!FindTextureByPath(lowName, &out.m_pObject));
    assert(!out.m_pObject && low->GetRefCount() == 1);
    assert(!g_spinLock.m_uiRecursionCount && !g_spinLock.m_uiOwningThreadID);
    CheckTileTextures(maps[0], low);
    Storage<TES> world;
    auto* tes = world.get();
    assert(!tes->RemoveTextureImage(lowName, 1));
    maps[0].FindOrInsertTexture(low);
    assert(!tes->RemoveTextureImage(lowName, 0));
    assert(maps[0].iCount == 1 && low->GetRefCount() == 2);
    assert(tes->RemoveTextureImage(lowName, 1));
    assert(!maps[0].iCount && low->GetRefCount() == 1);

    const char* suffixes[] = {"_g", "_hh", "_hl", "_n", "_s"};
    char name[260], expected[260];
    for (unsigned i = 0; i < 5; ++i)
    {
        assert(kShaderTextureSuffixes[i] && !std::strcmp(kShaderTextureSuffixes[i], suffixes[i]));
        BuildDataPath(name, "Textures\\a_b\\tile_n.dds", kShaderTextureSuffixes[i]);
        sprintf_s(expected, "DATA\\Textures\\a_b\\tile%s.dds", suffixes[i]);
        assert(!std::strcmp(name, expected));
    }
    assert(!kShaderTextureSuffixes[5]);
    std::puts("Win32 TES removal threshold and BSStream texture suffix paths passed");
    DAT_011f4468 = nullptr;
    BSTexturePalette_pTexMapA = nullptr;
    std::puts("Win32 texture palette: prefixes, purge limit, priority, replacement, stream, removal, recursive lock and reference counts passed");
}
