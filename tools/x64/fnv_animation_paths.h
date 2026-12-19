#pragma once

#include <cstring>
#include <string>
#include <vector>

namespace FnvStartup {
// PC 0x0048F500 compares the final component including its backslash.
// The upper/lower variants insert a tag before the first suffix.
inline std::string AnimationSectionName(const char* path, int section)
{
    const char* name = path ? std::strrchr(path, '\\') : nullptr;
    if (!name)
        return {};
    std::string result(name);
    if (section == 5 || section == 6)
    {
        const auto suffix = result.find('_');
        result.insert(suffix == std::string::npos ? result.size() : suffix, section == 5 ? "Up" : "Down");
    }
    return result;
}

// Model paths are relative to Data\Meshes. Never turn a model name from
// a plugin into an absolute path or a wildcard outside that directory.
inline bool ValidMeshPath(const std::string& path)
{
    if (path.empty() || path.size() >= 260 - sizeof("Data\\Meshes\\") + 1 ||
        path.find_first_of(":/?*\"<>|") != std::string::npos)
        return false;
    size_t start = 0;
    for (;;)
    {
        const auto end = path.find('\\', start);
        const auto stop = end == std::string::npos ? path.size() : end;
        if (start == stop || path[stop - 1] == '.' || path[stop - 1] == ' ')
            return false;
        if (end == std::string::npos)
            return true;
        start = end + 1;
    }
}

std::vector<std::string> FindAnimationFiles(const std::string& directory);
std::string ModelKey(const char* name);
}
