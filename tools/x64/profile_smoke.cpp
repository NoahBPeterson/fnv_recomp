#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "fnv_profile_paths.h"
#include <cstdio>
#include <cstring>

int main()
{
    static_assert(sizeof(void*) == 8, "smoke executable must be native x64");
    char root[260], install[260], documents[260], local[260], source[260], custom[260], output[260];
    if (!::GetCurrentDirectoryA(sizeof(root), root) ||
        sprintf_s(install, sizeof(install), "%s\\install", root) < 1 ||
        sprintf_s(documents, sizeof(documents), "%s\\documents", root) < 1 ||
        sprintf_s(local, sizeof(local), "%s\\local", root) < 1 ||
        sprintf_s(source, sizeof(source), "%s\\Fallout_default.ini", install) < 1 ||
        sprintf_s(custom, sizeof(custom), "%s\\Custom.ini", install) < 1 ||
        sprintf_s(output, sizeof(output), "%s\\FALLOUT.INI", install) < 1 ||
        !::CreateDirectoryA(install, nullptr))
        return 1;
    if (!::WritePrivateProfileStringA("General", "iNumHWThreads", "2", source))
        return 2;

    FnvStartup::ProfilePaths paths;
    if (!FnvStartup::PrepareProfilePaths(install, documents, local, paths) ||
        !std::strstr(paths.personal, "\\documents\\My Games\\FalloutNV\\") ||
        !std::strstr(paths.localAppData, "\\local\\FalloutNV\\") ||
        ::GetPrivateProfileIntA("General", "iNumHWThreads", 0, paths.mainIni) != 2)
        return 3;
    if (!::WritePrivateProfileStringA("General", "iNumHWThreads", "8", paths.mainIni) ||
        !FnvStartup::PrepareProfilePaths(install, documents, local, paths) ||
        ::GetPrivateProfileIntA("General", "iNumHWThreads", 0, paths.mainIni) != 8)
        return 4;
    if (!::WritePrivateProfileStringA("General", "bUseMyGamesDirectory", "0", custom) ||
        !FnvStartup::PrepareProfilePaths(install, nullptr, nullptr, paths) ||
        std::strcmp(paths.personal, paths.localAppData) != 0 ||
        _stricmp(paths.mainIni, output) != 0 ||
        ::GetPrivateProfileIntA("General", "iNumHWThreads", 0, paths.mainIni) != 2)
        return 5;

    std::puts("Profile paths: Documents and install-local branches passed; existing INI preserved.");
    return 0;
}
