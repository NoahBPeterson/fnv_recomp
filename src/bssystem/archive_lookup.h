#pragma once

#include "../../include/NiPointer.h"
#include "../../include/Archive.h"
#include "fnv_bsa_hash.h"
#include <mutex>

// Mounted archives share a list and lock with the native stream code.
struct LNode { Archive* item; LNode* next; };
extern LNode* DAT_011f8160;
extern bool DAT_011f8154;
bool __cdecl ArchiveManager_FindFile(const char* name, unsigned type);

namespace FnvStartup {
inline std::mutex& ArchiveListLock()
{
    static std::mutex lock;
    return lock;
}

inline BsaHash EntryHash(const ArchiveEntry& entry)
{
    return BsaHashWords(entry.m_uiHashLow, entry.m_uiHashHigh);
}

inline BsaHash FileEntryHash(const BSFileEntry& entry)
{
    return BsaHashWords((unsigned(entry.cFirst) << 24) | (unsigned(entry.cLength) << 16) |
                        (unsigned(entry.cSecondToLast) << 8) | entry.cLast, entry.uiCRC);
}

struct ArchiveIndexLock {
    explicit ArchiveIndexLock(Archive& archive) : section(archive.m_kLock.m_kCriticalSection)
    {
        EnterCriticalSection(&section);
    }
    ~ArchiveIndexLock() { LeaveCriticalSection(&section); }
    ArchiveIndexLock(const ArchiveIndexLock&) = delete;
    ArchiveIndexLock& operator=(const ArchiveIndexLock&) = delete;
private:
    CRITICAL_SECTION& section;
};

// Caller holds the archive lock. Check both names when collision checks are enabled.
inline bool FindArchiveRecord(Archive& archive, const BsaPath& key, unsigned& dir, unsigned& file)
{
    if (archive.HasStatus(1) || archive.HasStatus(8) || !archive.pDirectories)
        return false;
    const auto count = archive.GetDirectoryCount();
    dir = BsaFindHash(archive.pDirectories, count, key.folder, EntryHash);
    if (dir == count)
        return false;
    auto& folder = archive.pDirectories[dir];
    file = BsaFindHash(folder.m_pFiles, folder.m_uiCount, key.file, FileEntryHash);
    if (file == folder.m_uiCount)
        return false;

    if (DAT_011f8154)
    {
        if (archive.HasStatus(0x10) && archive.m_pDirectoryNames && archive.m_puiDirectoryNameOffsets &&
            key.directory != BsaNormalize(archive.m_pDirectoryNames + archive.m_puiDirectoryNameOffsets[dir]))
            return false;
        if (archive.HasStatus(0x20) && archive.m_pFileNames && archive.m_ppuiFileNameOffsets)
        {
            auto original = BsaNormalize(archive.m_pFileNames + archive.m_ppuiFileNameOffsets[dir][file]);
            if (original != key.stem + key.extension)
                return false;
        }
    }
    return true;
}

// 0x00af6160: keep a reference to the matching archive for the caller.
NiPointer<Archive> FindArchiveOwner(const char* path, unsigned type);
}
