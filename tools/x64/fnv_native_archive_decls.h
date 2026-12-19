#pragma once

class Archive;
class ArchiveFile;

bool ArchiveManager_OpenMasterArchives(const char* pluginList);

namespace FnvStartup {
struct ArchiveGuard {
    explicit ArchiveGuard(Archive& value);
    ~ArchiveGuard();
    ArchiveGuard(const ArchiveGuard&) = delete;
    ArchiveGuard& operator=(const ArchiveGuard&) = delete;
private:
    Archive& archive;
};
}

namespace {
ArchiveFile* OpenArchiveRecord(Archive&, unsigned sizeFlags, unsigned offsetFlags, unsigned buffer, const char* name);
}
