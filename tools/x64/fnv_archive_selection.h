#pragma once

#pragma pack(push, 8)
#include <algorithm>
#include <cstring>
#include <io.h>
#include <string>
#include <vector>
#pragma pack(pop)

namespace FnvStartup {

std::vector<std::string> FindPluginArchiveNames(const char* plugin, bool hasMasters);

inline bool IsPluginArchive(const char* plugin, const char* archive)
{
    if (!plugin || !*plugin || !archive || !*archive ||
        strpbrk(plugin, "\\/:*?\"<>|") || strpbrk(archive, "\\/:*?\"<>|"))
        return false;
    const char* pluginExt = strrchr(plugin, '.');
    const char* archiveExt = strrchr(archive, '.');
    if (!pluginExt || pluginExt == plugin || (_stricmp(pluginExt, ".esm") && _stricmp(pluginExt, ".esp")) ||
        !archiveExt || _stricmp(archiveExt, ".bsa"))
        return false;
    const auto stemLength = static_cast<size_t>(pluginExt - plugin);
    return static_cast<size_t>(archiveExt - archive) >= stemLength &&
           _strnicmp(plugin, archive, stemLength) == 0;
}

inline void SortArchiveNames(std::vector<std::string>& names)
{
    // Keep the deterministic order of FindFirstFile on the retail NTFS install.
    std::sort(names.begin(), names.end(), [](const std::string& a, const std::string& b) {
        const int folded = _stricmp(a.c_str(), b.c_str());
        return folded ? folded < 0 : a < b;
    });
}

// Like the retail CompileFiles pass: nonempty files in Data only and no glob
// for plugins without masters (including FalloutNV.esm).
inline std::vector<std::string> FindPluginArchives(const std::string& dataDir, const char* plugin, bool hasMasters)
{
    std::vector<std::string> names;
    if (!hasMasters || dataDir.empty() || !plugin || !*plugin)
        return names;

    struct __finddata64_t entry{};
    const auto separator = dataDir.back() == '\\' || dataDir.back() == '/' ? "" : "\\";
    const std::string pattern = dataDir + separator + "*.bsa";
    const auto search = _findfirst64(pattern.c_str(), &entry);
    if (search == -1)
        return names;
    struct SearchHandle {
        intptr_t value;
        ~SearchHandle() { _findclose(value); }
    } close{search};
    do
    {
        if (!(entry.attrib & _A_SUBDIR) && entry.size > 0 && IsPluginArchive(plugin, entry.name))
            names.emplace_back(entry.name);
    } while (_findnext64(search, &entry) == 0);
    SortArchiveNames(names);
    return names;
}

}
