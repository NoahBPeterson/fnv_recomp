// Only the runtime folder pointer widens on x64. The file array retains
// the PC record layout and is never relocated after publication.
BSArchiveHeader::BSArchiveHeader()
    : iTag(0x415342), iVersion(104), iHeaderSize(36), oFlags(0), iDirectories(0), iFiles(0),
      iDirectoryNamesLength(0), iFileNamesLength(0), iArchiveType(0), m_usReserved(0) {}

namespace {
constexpr unsigned HeaderBytes = 36;
static_assert(sizeof(BSArchiveHeader) == HeaderBytes, "Fixed-width PC BSA header");
static_assert(sizeof(BSFileEntry) == 16 && offsetof(BSFileEntry, uiCRC) == 4 &&
              offsetof(BSFileEntry, iSize) == 8 && offsetof(BSFileEntry, iOffset) == 12,
              "Fixed-width PC BSA file entry");

bool ShouldRetain(int setting, bool request)
{
    // PC 0x00afb170 accepts 1 unconditionally and 2 only when the
    // corresponding archive header bit was set.
    return setting == 1 || (setting == 2 && request);
}

struct PendingArchiveIndex {
    std::unique_ptr<ArchiveEntry[]> directories;
    std::vector<std::unique_ptr<BSFileEntry[]>> files;
    std::unique_ptr<char[]> folderNames, fileNames;
    std::unique_ptr<unsigned[]> folderNameOffsets;
    std::unique_ptr<unsigned*[]> fileNameOffsets;
    std::vector<std::unique_ptr<unsigned[]>> fileOffsets;
};
}

bool Archive::GetLoadStrings()
{
    const bool voice = (iArchiveType & 0x10) != 0;
    const bool fileNames = ShouldRetain(DAT_011ace00, HasArchiveFlag(0x10)) ||
                           ShouldRetain(DAT_011ace04, HasArchiveFlag(0x20));
    return (DAT_011acdf9 || DAT_011f8154 || HasArchiveFlag(0x80) || fileNames ||
            ShouldRetain(DAT_011acdfc, HasArchiveFlag(8))) && (!voice || fileNames);
}
bool Archive::Archive_CheckRetain(bool requested, int setting) { return ShouldRetain(setting, requested); }
bool Archive::SetBufferSize(unsigned bytes) { return BSFile::SetBufferSize(bytes); }

Archive::Archive(const char* path, int buffer, bool secondary, bool invalidateOtherArchives)
    : BSFile(path, READ_ONLY, static_cast<unsigned>(buffer), false), m_kTimeStamp{}, m_uiFileNamesOffset(0),
      m_uiCacheIndex(0xffffffffu), m_uiCacheOffset(0xffffffffu), m_ucStatus(1), unk1B5(0), unk1B6(0),
      m_pDirectoryNames(nullptr), m_puiDirectoryNameOffsets(nullptr), m_pFileNames(nullptr),
      m_ppuiFileNameOffsets(nullptr), m_uiID(0), unk1CC(0)
{
    static volatile long nextArchiveId = 0;
    m_uiID = static_cast<unsigned>(_InterlockedIncrement(&nextArchiveId)) - 1;
    if (!BSFile::Open(false, false))
        return;
    const unsigned archiveSize = BSFile::GetSize();
    if (archiveSize < HeaderBytes || Read(static_cast<BSArchiveHeader*>(this), HeaderBytes) != HeaderBytes ||
        !IsValid() || (iVersion != 103 && iVersion != 104) || iHeaderSize != HeaderBytes)
        return;
    if (iVersion == 103)
        ClearVersionFlag();
    if ((!HasArchiveFlag(1) && iDirectoryNamesLength) || (!HasArchiveFlag(2) && iFileNamesLength))
        return;
    const auto directoryEnd = static_cast<std::uint64_t>(iHeaderSize) +
                              static_cast<std::uint64_t>(iDirectories) * sizeof(FnvStartup::BsaRecord);
    const auto dataStart = directoryEnd + static_cast<std::uint64_t>(iFiles) * sizeof(FnvStartup::BsaRecord) +
        (HasArchiveFlag(1) ? iDirectories : 0u) + iDirectoryNamesLength + iFileNamesLength;
    if (dataStart > archiveSize)
        return;

    FILETIME modified{};
    WIN32_FILE_ATTRIBUTE_DATA attrs{};
    if (GetFileAttributesExA(path, GetFileExInfoStandard, &attrs))
        modified = attrs.ftLastWriteTime;
    m_kTimeStamp = {modified.dwLowDateTime, modified.dwHighDateTime};
    if (secondary)
    {
        m_ucStatus = 8;
        // The independent payload handle is used for entry reads, including
        // header-only secondary archives whose records live in the primary.
        BSFile::Close();
        m_bGood = true;
        return;
    }

    PendingArchiveIndex table;
    const bool keepNames = GetLoadStrings();
    // Read folder records and their blocks in the order used by the PC game.
    // Verify physical offsets rather than treating a disk offset as a pointer.
    std::vector<FnvStartup::BsaRecord> records(iDirectories);
    const auto directoryBytes = static_cast<unsigned>(directoryEnd - iHeaderSize);
    if (directoryBytes && Read(records.data(), directoryBytes) != directoryBytes)
        return;
    table.directories.reset(new ArchiveEntry[iDirectories]);
    table.files.resize(iDirectories);
    if (keepNames && HasArchiveFlag(1))
    {
        table.folderNames.reset(new char[iDirectoryNamesLength]);
        table.folderNameOffsets.reset(new unsigned[iDirectories]);
    }
    unsigned folderNameBytes = 0, filesLeft = iFiles;
    FnvStartup::BsaHash previousFolder = 0;
    char name[256];
    for (unsigned i = 0; i < iDirectories; ++i)
    {
        const auto& disk = records[i];
        auto& folder = table.directories[i];
        const auto key = FnvStartup::BsaHashWords(disk.hashLow, disk.hashHigh);
        if ((i && key < previousFolder) || disk.countOrSize > filesLeft ||
            disk.offset != static_cast<std::uint64_t>(GetPosition()) + iFileNamesLength)
            return;
        previousFolder = key;
        folder.m_uiHashLow = disk.hashLow;
        folder.m_uiHashHigh = disk.hashHigh;
        folder.m_uiCount = disk.countOrSize;
        filesLeft -= folder.m_uiCount;
        if (HasArchiveFlag(1))
        {
            unsigned char bytes{};
            if (Read(&bytes, 1) != 1 || !bytes || bytes > iDirectoryNamesLength - folderNameBytes ||
                Read(name, bytes) != bytes || name[bytes - 1] || std::memchr(name, 0, bytes - 1))
                return;
            if (table.folderNames)
            {
                std::memcpy(table.folderNames.get() + folderNameBytes, name, bytes);
                table.folderNameOffsets[i] = folderNameBytes;
            }
            folderNameBytes += bytes;
        }

        table.files[i].reset(new BSFileEntry[folder.m_uiCount]);
        FnvStartup::BsaHash previousFile = 0;
        for (unsigned j = 0; j < folder.m_uiCount; ++j)
        {
            FnvStartup::BsaRecord entry{};
            if (Read(&entry, sizeof(entry)) != sizeof(entry))
                return;
            const auto fileKey = FnvStartup::BsaHashWords(entry.hashLow, entry.hashHigh);
            // A zero-sized or invalidated record cannot be opened. Live data
            // must begin after all metadata and fit within the actual file.
            const auto offset = entry.offset & FnvStartup::BsaDataOffsetMask;
            const auto bytes = entry.countOrSize & FnvStartup::StoredSizeMask;
            if ((j && fileKey < previousFile) || (bytes && offset &&
                (offset < dataStart || static_cast<std::uint64_t>(offset) + bytes > archiveSize)))
                return;
            previousFile = fileKey;
            auto& file = table.files[i][j];
            file.cLast = static_cast<unsigned char>(entry.hashLow);
            file.cSecondToLast = static_cast<unsigned char>(entry.hashLow >> 8);
            file.cLength = static_cast<unsigned char>(entry.hashLow >> 16);
            file.cFirst = static_cast<unsigned char>(entry.hashLow >> 24);
            file.uiCRC = entry.hashHigh;
            file.iSize = entry.countOrSize;
            file.iOffset = entry.offset;
        }
    }
    if (filesLeft || folderNameBytes != iDirectoryNamesLength)
        return;

    m_uiFileNamesOffset = GetPosition();
    if (HasArchiveFlag(2))
    {
        // Validate the names even when the profile doesn't request caching.
        std::unique_ptr<char[]> names(new char[iFileNamesLength]);
        if (iFileNamesLength && Read(names.get(), iFileNamesLength) != iFileNamesLength)
            return;
        if (keepNames)
        {
            table.fileNameOffsets.reset(new unsigned*[iDirectories]);
            table.fileOffsets.resize(iDirectories);
        }
        unsigned position = 0;
        for (unsigned i = 0; i < iDirectories; ++i)
        {
            const auto count = table.directories[i].m_uiCount;
            if (keepNames)
                table.fileOffsets[i].reset(new unsigned[count]);
            for (unsigned j = 0; j < count; ++j)
            {
                const char* begin = names.get() + position;
                const auto* end = static_cast<const char*>(std::memchr(begin, 0, iFileNamesLength - position));
                if (!end || end == begin)
                    return;
                if (keepNames)
                    table.fileOffsets[i][j] = position;
                position = static_cast<unsigned>(end - names.get()) + 1;
            }
        }
        if (std::any_of(names.get() + position, names.get() + iFileNamesLength, [](char c) { return c != 0; }))
            return;
        if (keepNames)
            table.fileNames = std::move(names);
    }
    for (unsigned i = 0; i < iDirectories; ++i)
    {
        table.directories[i].m_pFiles = table.files[i].release();
        if (table.fileNameOffsets)
            table.fileNameOffsets[i] = table.fileOffsets[i].release();
    }
    pDirectories = table.directories.release();
    m_pDirectoryNames = table.folderNames.release();
    m_puiDirectoryNameOffsets = table.folderNameOffsets.release();
    m_pFileNames = table.fileNames.release();
    m_ppuiFileNameOffsets = table.fileNameOffsets.release();
    m_ucStatus = static_cast<unsigned char>((m_pDirectoryNames ? 0x10 : 0) | (m_pFileNames ? 0x20 : 0));
    if (DAT_011acdf9)
        ClearMatchedEntries();
    if (invalidateOtherArchives)
        FnvStartup::InvalidateMountedMatches(*this);
    SetBufferSize(0x4000);
}

Archive::~Archive()
{
    if (pDirectories)
        for (unsigned i = 0; i < iDirectories; ++i)
            delete[] pDirectories[i].m_pFiles;
    if (m_ppuiFileNameOffsets)
        for (unsigned i = 0; i < iDirectories; ++i)
            delete[] m_ppuiFileNameOffsets[i];
    delete[] pDirectories;
    delete[] m_pDirectoryNames;
    delete[] m_puiDirectoryNameOffsets;
    delete[] m_pFileNames;
    delete[] m_ppuiFileNameOffsets;
}
