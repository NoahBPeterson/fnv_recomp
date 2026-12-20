// Exercise the same NiFilename object as both the port and standalone provider.
#include "NiFilename.h"
#include "NiImagePath.h"
#include "NiPath.h"
#include "fnv_native_allocator.h"
#include <cassert>
#include <cstdio>
#include <cstring>

#include "BSSearchPath.h"
#include "MemoryManager.h"
#include <initializer_list>

extern MemoryManager g_memoryManager;
#include "path_methods.inl"

static void CheckSearchPaths()
{
    NiSearchPath base;
    assert(!base.m_uiNextPath && !base.m_acFilePath[0] && !base.m_acReferencePath[0]);
    base.SetPath("D:/Data//test.dds");
    strcpy_s(base.m_acReferencePath, "ref");
    char path[260];
    for (auto expected : {"D:\\Data\\test.dds", "test.dds", "ref\\Data\\test.dds", "ref\\test.dds"})
    {
        assert(base.ResolveSearchPath(path, sizeof(path)));
        assert(!std::strcmp(path, expected));
    }
    assert(!NiSearchFallbackPath[0] && !base.ResolveSearchPath(path, sizeof(path)));
    assert(base.m_uiNextPath == 4);
    strcpy_s(NiSearchFallbackPath, "textures/");
    assert(base.ResolveSearchPath(path, sizeof(path)) && !std::strcmp(path, "textures\\test.dds"));
    assert(!base.ResolveSearchPath(path, sizeof(path)));
    NiSearchFallbackPath[0] = 0;
    base.Reset_00aa2500();
    assert(base.ResolveSearchPath(path, sizeof(path)) && !std::strcmp(path, "D:\\Data\\test.dds"));
    base.SetPath(nullptr);
    assert(!base.m_acFilePath[0] && base.m_uiNextPath == 1);

    assert(!g_searchPathCreateCallback);
    BSSearchPath_InitCallback();
    assert(g_searchPathCreateCallback == BSSearchPath_GetBSSearchPath);
    auto* single = g_searchPathCreateCallback();
    assert(single && FnvMemory::Size(single) >= sizeof(BSSearchPath));
    single->SetPath("assets//texture.dds");
    for (int i = 0; i != 2; ++i)
    {
        single->Reset_00aa2500();
        assert(single->ResolveSearchPath(path, sizeof(path)));
        assert(!std::strcmp(path, "assets\\texture.dds"));
        assert(!single->ResolveSearchPath(path, sizeof(path)));
    }
    delete single;
    NiSearchPath_SetSearchPathCreateCallback(nullptr);
    std::puts("Win32 NiSearchPath: order, fallback, reset, BS callback and single-pass search passed.");
}

int main()
{
    assert(FnvMemory::Initialize());
    CheckSearchPaths();
    NiFilename parts("D:\\Data\\Textures\\wash.diffuse.dds");
    assert(!std::strcmp(parts.GetDir(), "\\Data\\Textures\\"));
    assert(!std::strcmp(parts.m_acDrive, "D:"));
    assert(!std::strcmp(parts.m_acBaseName, "wash.diffuse"));
    assert(!std::strcmp(parts.GetExt(), ".dds"));
    assert(!parts.m_acPlatformSubDir[0]);
    parts.SetPlatformSubDir("PC");
    const char expected[] = "D:\\Data\\Textures\\PC\\wash.diffuse.dds";
    char path[260] = "untouched";
    assert(!parts.GetFullPath(nullptr, 260));
    assert(!parts.GetFullPath(path, sizeof(expected)-1));
    assert(!std::strcmp(path, "untouched"));
    assert(parts.GetFullPath(path, sizeof(expected)));
    assert(!std::strcmp(path, expected));
    parts.SetDrive("");
    parts.SetDir("ref/");
    parts.SetPlatformSubDir("alt/");
    strcpy_s(parts.m_acExtension, "tga");
    assert(parts.GetFullPath(path, sizeof(path)));
    assert(!std::strcmp(path, "ref/alt/wash.diffuse.tga"));
    assert(NiPath_Standardize(path) && !std::strcmp(path, "ref\\alt\\wash.diffuse.tga"));
    assert(!NiPath_Standardize(path) && !NiPath_Standardize(nullptr));
    strcpy_s(path, "//server///dir//file");
    assert(NiPath_Standardize(path) && !std::strcmp(path, "\\\\server\\dir\\file"));
    NiFilename bare("no_ext");
    assert(bare.GetFullPath(path, sizeof(path)) && !std::strcmp(path, "no_ext"));
    char subdir[] = "PC";
    auto copy = NiImagePath::CreatePlatformPath("base\\water.dds");
    assert(copy && !std::strcmp(copy, "base\\water.dds"));
    _NiFree_00aa10f0(copy);
    NiImagePath::platformDirectory = subdir;
    copy = NiImagePath::CreatePlatformPath("base\\water.dds");
    assert(copy && !std::strcmp(copy, "base\\PC\\water.dds"));
    _NiFree_00aa10f0(copy);
    NiImagePath::platformDirectory = nullptr;
    std::puts("Win32 NiFilename: split, exact fit, undersized, subdirectory, UNC, extension and image path passed.");
}
