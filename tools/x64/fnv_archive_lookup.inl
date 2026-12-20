// Native archive lookup, shared by the game and stream tests.
namespace {

std::unordered_set<std::string>& InvalidationPaths()
{
    static std::unordered_set<std::string> paths;
    return paths;
}

// PC 0x00afb2a0 and 0x00afb190. The high bit of the stored data offset
// is distinct from the archive-wide compression and per-file size bits.
bool IsUsableEntry(Archive& archive, BSFileEntry& entry, const FnvStartup::BsaPath& path)
{
    using namespace FnvStartup;
    if (!(entry.iSize & 0x3fffffffu) || !(entry.iOffset & BsaDataOffsetMask) ||
        ((entry.iOffset & BsaInvalidated) != 0) != archive.HasStatus(8))
        return false;
    if (DAT_011acdf9 && !(entry.iSize & BsaInvalidated))
    {
        const auto dataPath = std::string("Data\\") + path.relative;
        char resolved[260];
        if (FnvStartup::ResolveLooseFile(dataPath.c_str(), resolved, 4))
        {
            WIN32_FILE_ATTRIBUTE_DATA attrs{};
            const FILETIME archived{archive.m_kTimeStamp.uiLow, archive.m_kTimeStamp.uiHigh};
            if (GetFileAttributesExA(resolved, GetFileExInfoStandard, &attrs) &&
                CompareFileTime(&attrs.ftLastWriteTime, &archived) > 0)
            {
                entry.iOffset &= BsaInvalidated;
                return false;
            }
        }
        entry.iSize |= BsaInvalidated;
    }
    return true;
}

// PC 0x00af9c50 / 0x00afa120: locate both hashes in the ordered native records.
// The caller holds the archive list lock; the file name cache is also used by
// the stream and needs the archive's own lock.
bool FindArchiveEntry(Archive& archive, const FnvStartup::BsaPath& key, unsigned& dir, unsigned& file,
                      bool checkLoose = true)
{
    using namespace FnvStartup;
    const ArchiveIndexLock lock(archive);

    return FindArchiveRecord(archive, key, dir, file) &&
           (!checkLoose || IsUsableEntry(archive, archive.pDirectories[dir].m_pFiles[file], key));
}

NiPointer<Archive> GetArchiveMatch(const char* path, unsigned type, unsigned& dir, unsigned& file)
{
    FnvStartup::BsaPath key;
    if (!DAT_011acdf8 || !key.Parse(path))
        return nullptr;
    const bool inferType = type == FnvStartup::BsaAutoType;
    if (inferType)
        type = FnvStartup::BsaArchiveType(key.extension);
    const std::lock_guard<std::mutex> lock(ArchiveListLock());
    for (auto* node = DAT_011f8160; node; node = node->next)
        if (node->item->HasArchiveTypeFlags(type) && FindArchiveEntry(*node->item, key, dir, file))
            return node->item;
    // Some retail archives do not advertise every extension they contain
    // (the Steam Misc BSA has menu XML but no menu bit). If the caller asked
    // for auto-detection, search those mislabeled archives as a second pass.
    if (inferType)
        for (auto* node = DAT_011f8160; node; node = node->next)
            if (!node->item->HasArchiveTypeFlags(type) && FindArchiveEntry(*node->item, key, dir, file))
                return node->item;
    return nullptr;
}

void ClearNativeArchiveList()
{
    const std::lock_guard<std::mutex> lock(ArchiveListLock());
    InvalidationPaths().clear();
    while (DAT_011f8160)
    {
        auto* node = DAT_011f8160;
        DAT_011f8160 = node->next;
        node->item->DecRefCount();
        delete node;
    }
}

// The insertion tests below retain the order in the PC loader (0x00af4be0).
unsigned ArchiveRank(const char* name)
{
    const char* baseName = strrchr(name, '\\');
    const auto fileName = FnvStartup::BsaNormalize(baseName ? baseName + 1 : name);
    constexpr const char* prefixes[] = {"fallo", "deadm", "hones", "lones", "oldwo", "updat"};
    for (unsigned i = 0; i < sizeof(prefixes) / sizeof(*prefixes); ++i)
        if (fileName.compare(0, 5, prefixes[i]) == 0)
            return i;
    return 6;
}

// Caller holds ArchiveListLock. Paths have already been resolved by FileFinder
// so the INI, update pass, and plugin pass can share a single mount.
Archive* FindMountedArchive(const char* resolved)
{
    for (auto* node = DAT_011f8160; node; node = node->next)
        if (_stricmp(node->item->pFileName, resolved) == 0)
            return node->item;
    return nullptr;
}

}

// Invalidation policy and its storage are native too. Never feed resized
// ArchiveEntry arrays to the retail offset-based invalidation shells.
void ArchiveManager_LoadInvalidationFile(const char* filename)
{
    char resolved[260]{};
    std::unordered_set<std::string> paths;
    if (FnvStartup::ResolveLooseFile(filename, resolved, 0))
    {
        std::ifstream input(resolved);
        std::string line;
        while (std::getline(input, line))
        {
            const auto first = line.find_first_not_of(" \t\r");
            const auto last = line.find_last_not_of(" \t\r");
            if (first == std::string::npos || line[first] == '#')
                continue;
            FnvStartup::BsaPath path;
            if (path.Parse(line.substr(first, last - first + 1).c_str()))
                paths.insert(path.relative);
        }
    }
    const std::lock_guard<std::mutex> lock(ArchiveListLock());
    InvalidationPaths().swap(paths);
}

void Archive::ClearMatchedEntries()
{
    const std::lock_guard<std::mutex> lock(ArchiveListLock());
    for (const auto& value : InvalidationPaths())
    {
        FnvStartup::BsaPath key;
        if (!key.Parse(value.c_str()))
            continue;
        unsigned dir, index;
        if (FindArchiveEntry(*this, key, dir, index, false))
            pDirectories[dir].m_pFiles[index].iOffset &= FnvStartup::BsaInvalidated;
    }
}

namespace FnvStartup {
void InvalidateMountedMatches(Archive& source)
{
    if (!source.pDirectories)
        return;
    const std::lock_guard<std::mutex> lock(ArchiveListLock());
    for (auto* node = DAT_011f8160; node; node = node->next)
    {
        auto& archive = *node->item;
        if (&archive == &source || !archive.pDirectories || !(archive.GetFlags() & source.GetFlags()))
            continue;
        const ArchiveGuard guard(archive);
        for (unsigned d = 0; d < source.GetDirectoryCount(); ++d)
        {
            const auto& folder = source.pDirectories[d];
            const auto dir = BsaFindHash(archive.pDirectories, archive.GetDirectoryCount(), EntryHash(folder), EntryHash);
            if (dir == archive.GetDirectoryCount())
                continue;
            auto& oldFolder = archive.pDirectories[dir];
            for (unsigned f = 0; f < folder.m_uiCount; ++f)
            {
                const auto index = BsaFindHash(oldFolder.m_pFiles, oldFolder.m_uiCount,
                                               FileEntryHash(folder.m_pFiles[f]), FileEntryHash);
                if (index != oldFolder.m_uiCount)
                    oldFolder.m_pFiles[index].iSize = 0;
            }
        }
    }
}
}

NiPointer<Archive> FnvStartup::FindArchiveOwner(const char* path, unsigned type)
{
    unsigned dir, file;
    return GetArchiveMatch(path, type, dir, file);
}

namespace fnv_00af5320 {
Archive* FindArchiveByName(const char* path)
{
    char resolved[260];
    if (!FnvStartup::ResolveLooseFile(path, resolved, 0))
        return nullptr;
    const std::lock_guard<std::mutex> lock(ArchiveListLock());
    return FindMountedArchive(resolved);
}
}

namespace fnv_00af5700 {
bool ArchiveManager_CloseArchive(char* path)
{
    char resolved[260];
    if (!FnvStartup::ResolveLooseFile(path, resolved, 0))
        return false;
    NiPointer<Archive> archive;
    {
        const std::lock_guard<std::mutex> lock(ArchiveListLock());
        for (auto** cursor = &DAT_011f8160; *cursor; cursor = &(*cursor)->next)
        {
            auto* node = *cursor;
            if (_stricmp(node->item->pFileName, resolved))
                continue;
            archive = node->item;
            *cursor = node->next;
            node->item->DecRefCount();
            delete node;
            for (auto& row : DAT_011f8190)
                for (auto& slot : row)
                    if (slot.m_pObject == archive.m_pObject)
                        slot = nullptr;
            break;
        }
    }
    return archive.m_pObject != nullptr;
}
}

namespace fnv_00af5fa0 {
BSFile* ArchiveManager_GetFile(const char* path, unsigned size, unsigned type)
{
    unsigned dir, file;
    const auto archive = GetArchiveMatch(path, type, dir, file);
    return archive ? archive->OpenFile(dir, file, size, path) : nullptr;
}
}

// A narrowly typed setup/teardown API also used by the isolated archive tests.
// Production reaches the same loader via WinMain, BuildFileList, and CompileFiles.
bool FnvStartup::MountArchiveFile(const char* path)
{
    return fnv_00af4be0::LoadBSAFileHook(path, 0, false) != nullptr;
}

namespace fnv_00af4be0 {
Archive* LoadBSAFileHook(const char* path, unsigned short types, bool invalidateOtherArchives)
{
    char resolved[260];
    if (!DAT_011acdf8 || !FnvStartup::ResolveLooseFile(path, resolved, 0))
        return nullptr;
    const bool reuse = !types && !invalidateOtherArchives;
    if (reuse)
    {
        const std::lock_guard<std::mutex> lock(ArchiveListLock());
        if (auto* mounted = FindMountedArchive(resolved))
            return mounted;
    }
    NiPointer<Archive> archive = new Archive(resolved, 0x40000, false, invalidateOtherArchives);
    if (!archive->IsFileGood() || archive->HasStatus(1))
        return nullptr;

    const auto rank = ArchiveRank(resolved);
    const std::lock_guard<std::mutex> lock(ArchiveListLock());
    if (reuse)
        if (auto* mounted = FindMountedArchive(resolved))
            return mounted;
    LNode** position = &DAT_011f8160;
    if (rank == 0)
    {
        while (*position)
            position = &(*position)->next;
    }
    else
    {
        while (*position)
        {
            const auto existing = ArchiveRank((*position)->item->pFileName);
            if (existing == 0 || existing == 1 || (existing == 2 && rank > 1) ||
                (existing == 3 && rank > 2) || ((existing == 4 || existing == 5) && rank > 3))
                break;
            position = &(*position)->next;
        }
        if (!*position)
            position = &DAT_011f8160;
    }
    if (types)
        archive->iArchiveType = types;
    auto* node = new LNode{archive.m_pObject, *position};
    archive->IncRefCount();
    *position = node;
    return archive.m_pObject;
}
}

// 0x004624b0: mount Update.bsa between the early INI mounts and CompileFiles.
void FnvStartup::MountUpdateArchive()
{
    fnv_00af4be0::LoadBSAFileHook("Update.bsa", 0, false);
}

// 0x00463070: mount each selected plugin's archives before constructing forms.
void FnvStartup::MountPluginArchives(const char* pluginName, bool hasMasters)
{
    if (!DAT_011acdf8)
        return;
    for (const auto& name : FindPluginArchiveNames(pluginName, hasMasters))
        fnv_00af4be0::LoadBSAFileHook((std::string("Data\\") + name).c_str(), 0, false);
}
