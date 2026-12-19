#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <cstdio>
#include <cstring>

#include "fnv_profile_paths.h"
#include "fnv_startup_state.h"

// Both the old address-derived readers and native accessors use these arrays.
char DAT_01202fa0[260];
char DAT_01202e98[260];

namespace FnvStartup {
namespace {
constexpr char localIniOverride[] = "Custom.ini";
constexpr char defaultIni[] = "Fallout_default.ini";

bool Join(char (&out)[260], const char* dir, const char* file)
{
    if (!dir || !dir[0])
        return false;
    const size_t n = std::strlen(dir);
    const char* separator = dir[n - 1] == '\\' || dir[n - 1] == '/' ? "" : "\\";
    return sprintf_s(out, sizeof(out), "%s%s%s", dir, separator, file) > 0;
}

bool EnsureDirectory(const char* directory)
{
    const int rc = ::SHCreateDirectoryExA(nullptr, directory, nullptr);
    if (rc == ERROR_SUCCESS || rc == ERROR_ALREADY_EXISTS || rc == ERROR_FILE_EXISTS)
    {
        const DWORD attributes = ::GetFileAttributesA(directory);
        return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
    }
    return false;
}

bool MakeIniIfMissing(const char* install, const char* output)
{
    const DWORD attributes = ::GetFileAttributesA(output);
    if (attributes != INVALID_FILE_ATTRIBUTES)
        return !(attributes & FILE_ATTRIBUTE_DIRECTORY);

    char source[260];
    if (!Join(source, install, defaultIni))
        return false;
    if (::CopyFileA(source, output, TRUE))
        return true;
    // Treat a regular file created by a concurrent launcher as success.
    const DWORD error = ::GetLastError();
    if (error != ERROR_FILE_EXISTS && error != ERROR_ALREADY_EXISTS)
        return false;
    const DWORD existing = ::GetFileAttributesA(output);
    return existing != INVALID_FILE_ATTRIBUTES && !(existing & FILE_ATTRIBUTE_DIRECTORY);
}
}

bool PrepareProfilePaths(const char* install, const char* documents, const char* local, ProfilePaths& result) noexcept
{
    ProfilePaths paths;
    char custom[260], adjacent[260];
    if (!Join(custom, install, localIniOverride) || !Join(adjacent, install, MainIniName))
        return false;

    const auto useDocuments = [](const char* path) {
        return ::GetPrivateProfileIntA("General", "bUseMyGamesDirectory", 1, path) != 0;
    };
    if (useDocuments(custom) && useDocuments(adjacent))
    {
        if (!Join(paths.personal, documents, "My Games\\FalloutNV\\") ||
            !Join(paths.localAppData, local, "FalloutNV\\") ||
            !EnsureDirectory(paths.personal) || !EnsureDirectory(paths.localAppData))
            return false;
    }
    else if (!Join(paths.personal, install, "") || !Join(paths.localAppData, install, ""))
        return false;

    if (!Join(paths.mainIni, paths.personal, MainIniName) || !MakeIniIfMissing(install, paths.mainIni))
        return false;
    result = paths;
    return true;
}

bool InitializeProfilePaths(char (&mainIni)[260]) noexcept
{
    char install[260], documents[260]{}, local[260]{};
    const DWORD length = ::GetCurrentDirectoryA(sizeof(install), install);
    if (!length || length >= sizeof(install))
        return false;
    ::SHGetFolderPathA(nullptr, CSIDL_PERSONAL, nullptr, SHGFP_TYPE_CURRENT, documents);
    ::SHGetFolderPathA(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, local);
    ProfilePaths paths;
    if (!PrepareProfilePaths(install, documents, local, paths))
        return false;
    strcpy_s(DAT_01202fa0, paths.personal);
    strcpy_s(DAT_01202e98, paths.localAppData);
    strcpy_s(mainIni, paths.mainIni);
    return true;
}

}
