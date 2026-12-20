#include "fnv_animation_paths.h"

// 0x00447300 -> 0x00afe420. The search is not recursive; ModelLoader
// supplies each extra locomotion directory explicitly. Keep the returned
// names mesh-relative even when the data directory is on another drive.
std::vector<std::string> FnvStartup::FindAnimationFiles(const std::string& directory)
{
    std::vector<std::string> files;
    if (!ValidMeshPath(directory))
        return files;
    const auto prefix = directory + '\\';
    std::unordered_set<std::string> seen;
    const auto add = [&](const char* name, Archive* archive, BSFileEntry* entry) {
        const auto length = std::strlen(name);
        if (length <= 3 || _stricmp(name + length - 3, ".kf") || std::strchr(name, '\\'))
            return;
        const auto path = prefix + name;
        if (!ValidMeshPath(path))
            return;
        const auto normalized = BsaNormalize(path);
        if (seen.count(normalized))
            return;
        if (archive)
        {
            BsaPath key;
            if (!key.Parse(("meshes\\" + path).c_str()) || key.file != FileEntryHash(*entry) ||
                !IsUsableEntry(*archive, *entry, key))
                return;
        }
        seen.insert(normalized);
        files.push_back(path);
    };
    if ((!DAT_011acdf8 || DAT_011acdf9) && g_fileFinder && !g_fileFinder->BaseDirectory().empty())
    {
        const auto pattern = g_fileFinder->BaseDirectory() + "\\Data\\Meshes\\" + prefix + "*.KF";
        WIN32_FIND_DATAA found{};
        struct Search {
            HANDLE handle;
            ~Search() { if (handle != INVALID_HANDLE_VALUE) FindClose(handle); }
        } search{FindFirstFileA(pattern.c_str(), &found)};
        if (search.handle != INVALID_HANDLE_VALUE)
        {
            do {
                if (!(found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                    add(found.cFileName, nullptr, nullptr);
            } while (FindNextFileA(search.handle, &found));
        }
    }
    if (!DAT_011acdf8)
        return files;

    const auto folderName = BsaNormalize("meshes\\" + directory);
    const auto hash = BsaHashName(folderName);
    const std::lock_guard<std::mutex> guard(ArchiveListLock());
    for (auto* node = DAT_011f8160; node; node = node->next)
    {
        auto& archive = *node->item;
        if (!archive.HasArchiveTypeFlags(1))
            continue;
        const ArchiveGuard lock(archive);
        if (archive.HasStatus(1) || archive.HasStatus(8) || !archive.pDirectories ||
            !archive.m_pFileNames || !archive.m_ppuiFileNameOffsets)
            continue;
        const auto count = archive.GetDirectoryCount();
        const auto dir = BsaFindHash(archive.pDirectories, count, hash, EntryHash);
        if (dir == count || !archive.m_ppuiFileNameOffsets[dir])
            continue;
        if (archive.m_pDirectoryNames && archive.m_puiDirectoryNameOffsets &&
            folderName != BsaNormalize(archive.m_pDirectoryNames + archive.m_puiDirectoryNameOffsets[dir]))
            continue;
        const auto& folder = archive.pDirectories[dir];
        for (unsigned i = 0; i < folder.m_uiCount; ++i)
            add(archive.m_pFileNames + archive.m_ppuiFileNameOffsets[dir][i], &archive, folder.m_pFiles + i);
    }
    return files;
}
