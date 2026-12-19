#include "fnv_loose_files.h"
#include "fnv_bsa_record.h"
#include "fnv_archive_selection.h"

#include <cstdio>
#include <direct.h>
#include <fstream>

namespace {
bool CheckDlcDiscovery(const char* data)
{
    constexpr struct { const char* plugin; const char* required; } retail[] = {
        {"DeadMoney.esm", "DeadMoney - Sounds.bsa"}, {"HonestHearts.esm", "HonestHearts - Sounds.bsa"},
        {"OldWorldBlues.esm", "OldWorldBlues - Sounds.bsa"}, {"LonesomeRoad.esm", "LonesomeRoad - Sounds.bsa"},
        {"GunRunnersArsenal.esm", "GunRunnersArsenal - Sounds.bsa"}, {"ClassicPack.esm", "ClassicPack - Main.bsa"},
        {"CaravanPack.esm", "CaravanPack - Main.bsa"}, {"MercenaryPack.esm", "MercenaryPack - Main.bsa"},
        {"TribalPack.esm", "TribalPack - Main.bsa"},
    };
    size_t total = 0;
    for (const auto& expected : retail)
    {
        const auto names = FnvStartup::FindPluginArchives(data, expected.plugin, true);
        if (std::none_of(names.begin(), names.end(), [&](const std::string& name) {
            return _stricmp(name.c_str(), expected.required) == 0;
        }))
        {
            std::fprintf(stderr, "Missing %s for %s\n", expected.required, expected.plugin);
            return false;
        }
        total += names.size();
        for (const auto& name : names)
            std::printf("%s: %s\n", expected.plugin, name.c_str());
    }
    std::printf("Discovered %zu BSA files for the nine retail add-ons.\n", total);
    return true;
}
}

int main(int argc, char** argv)
{
    static_assert(sizeof(void*) == 8, "AMD64 test");
    static_assert(sizeof(FnvStartup::BsaRecord) == 16, "the disk format must remain 32-bit");

    if (_mkdir("game") || _mkdir("game/Data") || _mkdir("game/extra"))
        return 2;
    std::ofstream("game/collision.txt") << "root";
    std::ofstream("game/Data/collision.txt") << "data";
    std::ofstream("game/Data/plugin.esm") << "fixture";
    std::ofstream("game/extra/extra.txt") << "fixture";
    std::ofstream("game/Data/Plugin - Sounds.BSA") << "fixture";
    std::ofstream("game/Data/Plugin - Main.bsa") << "fixture";
    std::ofstream("game/Data/Plugin.bsa") << "fixture";
    std::ofstream("game/Data/Plugin - Empty.bsa");
    std::ofstream("game/Data/PluginLongWithoutExtension") << "fixture";
    std::ofstream("game/Data/Other - Main.bsa") << "fixture";
    std::ofstream("game/extra/Plugin - Foreign.bsa") << "fixture";
    if (_mkdir("game/Data/Plugin - Directory.bsa"))
        return 2;

    FnvStartup::LooseFilePaths files;
    if (files.SetBase("absent") || !files.SetBase("game"))
        return 3;
    files.AddPath("Data");
    files.AddPath("data");
    files.AddPath("extra");
    char resolved[260];
    char root[260], data[260], path[260];
    if (!_fullpath(root, "game/collision.txt", sizeof(root)) ||
        !_fullpath(data, "game/Data/collision.txt", sizeof(data)) ||
        !_fullpath(path, "game/Data/plugin.esm", sizeof(path)))
        return 1;
    if (!files.Resolve("collision.txt", resolved, true, true) || _stricmp(resolved, root) != 0 ||
        !files.Resolve("collision.txt", resolved, false, true) || _stricmp(resolved, data) != 0)
        return 4;
    if (files.Resolve("plugin.esm", resolved, true, false) ||
        !files.Resolve("plugin.esm", resolved, false, true) || _stricmp(resolved, path) != 0 ||
        !files.Resolve(path, resolved, true, false) || files.Resolve(path, resolved, false, true))
        return 5;
    if (!files.Resolve("extra.txt", resolved, false, true) ||
        files.Resolve("not-present", resolved, true, true) || resolved[0] ||
        files.Resolve("Data", resolved, true, false))
        return 6;
    std::puts("FileFinder: base/search order, search flags, missing files and directories passed.");
    using FnvStartup::FindPluginArchives;
    const std::vector<std::string> expected{"Plugin - Main.bsa", "Plugin - Sounds.BSA", "Plugin.bsa"};
    if (FindPluginArchives("game/Data", "plugin.EsM", true) != expected ||
        FindPluginArchives("game/Data", "plugin.esp", true) != expected ||
        !FindPluginArchives("game/Data", "plugin.esm", false).empty() ||
        !FindPluginArchives("game/Data", "other.esp", false).empty() ||
        !FindPluginArchives("game/Data", "bad\\plugin.esm", true).empty() ||
        !FindPluginArchives("game/Data", "plu*.esm", true).empty() ||
        !FindPluginArchives("game/Data", "plugin.esl", true).empty() ||
        !FindPluginArchives("game/Data", ".esm", true).empty() ||
        !FindPluginArchives("game/absent", "plugin.esm", true).empty())
        return 7;
    std::puts("Plugin archive discovery: matching stems, stable order, master gate and file filtering passed.");
    if (argc == 2 && !CheckDlcDiscovery(argv[1]))
        return 8;
    if (argc > 2)
        return 9;
    return 0;
}
