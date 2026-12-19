// Shared by the AMD64 game linker and the isolated archive tests. The
// matching sources retain their unrelated symbols; these implementations own
// the native file stream and archive state.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>
#include <fstream>
#include <mutex>
#include <unordered_set>

#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiPointer.h"
#undef FNV64_NIPOINTER_INLINE_BODIES
#include "Archive.h"
#include "ArchiveFile.h"
#include "BSFileEntry.h"
#include "CompressedArchiveFile.h"
#include "MemoryManager.h"
#include "fnv_archive_selection.h"
#include "fnv_bsa_hash.h"
#include "fnv_bsa_record.h"
#include "fnv_file_finder.h"
#include "fnv_world_loading.h"
#include "fnv_native_archive_decls.h"
#include "filefinder_filefinder_decls.h"
#include "archive_lookup.h"

using FnvStartup::ArchiveListLock;
using FnvStartup::EntryHash;
LNode* DAT_011f8160 = nullptr;
NiPointer<Archive> DAT_011f8190[2][9];
bool DAT_011acdf8 = false;
bool DAT_011acdf9 = false;
bool DAT_011f8154 = false;
int DAT_011acdfc, DAT_011ace00, DAT_011ace04;
char DAT_011f8050[260];
char *DAT_011f8158, *DAT_011f815c;
unsigned DAT_011f8164;

extern MemoryManager g_memoryManager;
namespace {
std::string archiveListSetting, invalidationFileSetting;
}

void ArchiveManager_Init(bool enabled, const char* master, const char* list, unsigned buffer)
{
    archiveListSetting = list ? list : "";
    DAT_011f815c = archiveListSetting.empty() ? nullptr : &archiveListSetting[0];
    DAT_011acdf8 = enabled;
    DAT_011f8164 = buffer;
    strcpy_s(DAT_011f8050, master && strlen(master) < sizeof(DAT_011f8050) ? master : "");
}

void ArchiveManager_SetInvalidation(bool enabled, const char* filename)
{
    invalidationFileSetting = filename ? filename : "";
    DAT_011f8158 = invalidationFileSetting.empty() ? nullptr : &invalidationFileSetting[0];
    DAT_011acdf9 = enabled;
}

void ArchiveManager_SetCheckRuntimeCollisions(bool enabled) { DAT_011f8154 = enabled; }
void SetRetainStringAndOffsetTables(int directories, int names, int offsets)
{
    DAT_011acdfc = directories;
    DAT_011ace00 = names;
    DAT_011ace04 = offsets;
}
void ArchiveManager_SetStartupFinished() { DAT_011f8164 = 0x20000; }
void Archive::Lock() { EnterCriticalSection(&m_kLock.m_kCriticalSection); }
void Archive::Unlock() { LeaveCriticalSection(&m_kLock.m_kCriticalSection); }
FUN_0044fae0_CriticalSection::~FUN_0044fae0_CriticalSection() { DeleteCriticalSection(&m_kCriticalSection); }

void NiFile_SetFileCreateFunc(NiFile* (*)(const char*, NiFile::OpenMode, unsigned));
extern "C" void NiFile_SetFileAccessFunc(bool (*)(const char*, NiFile::OpenMode));
namespace fnv_00af4be0 { Archive* LoadBSAFileHook(const char*, unsigned short, bool); }

#include "fnv_native_binary_stream.inl"
#include "fnv_native_file_streams.inl"
#include "fnv_archive_lookup.inl"
#include "fnv_native_archive_payload.inl"
#include "fnv_native_archive_index.inl"
#include "fnv_file_finder.inc"
#include "fnv_animation_files.inl"

void NiFile_SetFileCreateFunc(NiFile* (*callback)(const char*, NiFile::OpenMode, unsigned))
{
    DAT_011ac224 = callback ? callback : NiFile_DefaultFileCreateFunc;
}
extern "C" void NiFile_SetFileAccessFunc(bool (*callback)(const char*, NiFile::OpenMode))
{
    DAT_011ac228 = callback ? callback : NiFile_DefaultFileAccessFunc;
}
bool NiFile_Access(const char* name, NiFile::OpenMode mode) { return DAT_011ac228(name, mode); }
bool NiFile_Access(const char* name, int mode)
{
    return mode >= NiFile::READ_ONLY && mode <= NiFile::APPEND_ONLY
         && NiFile_Access(name, static_cast<NiFile::OpenMode>(mode));
}
NiFile* NiFile::GetFile(const char* name, OpenMode mode, unsigned size) { return DAT_011ac224(name, mode, size); }
NiFile* NiFile::GetFile(const char* name, int mode, unsigned size)
{
    return mode >= READ_ONLY && mode <= APPEND_ONLY ? GetFile(name, static_cast<OpenMode>(mode), size) : nullptr;
}

bool ArchiveManager_FindFile(const char* name, unsigned type)
{
    return FnvStartup::FindArchiveOwner(name, type).m_pObject != nullptr;
}
bool ArchiveManager_OpenMasterArchives(const char* pluginList)
{
    if (!DAT_011acdf8)
        return true;
    if (DAT_011acdf9 && DAT_011f8158)
        ArchiveManager_LoadInvalidationFile(DAT_011f8158);
    std::string archives = DAT_011f815c ? DAT_011f815c : "";
    if (pluginList && *pluginList)
    {
        std::ifstream plugins(pluginList);
        std::string line;
        while (std::getline(plugins, line))
        {
            const auto first = line.find_first_not_of(" \t\r");
            if (first == line.npos || line[first] == '#')
                continue;
            line = line.substr(first, line.find_last_not_of(" \t\r") - first + 1);
            const auto dot = line.find_last_of('.');
            if (dot == line.npos || (_stricmp(line.c_str() + dot, ".esm") && _stricmp(line.c_str() + dot, ".esp")))
                continue;
            const auto file = line.substr(0, dot) + ".bsa";
            if (!FnvStartup::IsPluginArchive(line.c_str(), file.c_str()))
                continue;
            char resolved[260];
            if (!FnvStartup::ResolveLooseFile(file.c_str(), resolved, 0))
                continue;
            if (!archives.empty())
                archives += ',';
            archives += file;
        }
    }

    constexpr unsigned buffers[9] = {65536, 65536, 16384, 65536, 16384, 16384, 16384, 16384, 16384};
    bool allMounted = true;
    for (size_t start = 0; start < archives.size(); )
    {
        const auto comma = archives.find(',', start);
        const auto token = archives.substr(start, comma == archives.npos ? comma : comma - start);
        start = comma == archives.npos ? archives.size() : comma + 1;
        const auto first = token.find_first_not_of(" \t\r\n");
        if (first == token.npos)
            continue;
        const auto name = token.substr(first, token.find_last_not_of(" \t\r\n") - first + 1);
        NiPointer<Archive> archive = fnv_00af4be0::LoadBSAFileHook(name.c_str(), 0, false);
        if (!archive)
        {
            allMounted = false;
            continue;
        }
        const std::lock_guard<std::mutex> lock(ArchiveListLock());
        for (unsigned kind = 0; kind < 9; ++kind)
            if (archive->HasType(kind) && !DAT_011f8190[0][kind])
            {
                DAT_011f8190[0][kind] = archive;
                if (buffers[kind] > archive->m_uiBufferAllocSize)
                    archive->SetBufferSize(buffers[kind]);
            }
    }
    return allMounted;
}

void ClearArchiveTables()
{
    ClearNativeArchiveList();
    for (auto& row : DAT_011f8190)
        for (auto& archive : row)
            archive = nullptr;
}
namespace fnv_00af44f0 {
void Archive_UpdateState_00af44f0()
{
    DAT_011f8158 = DAT_011f815c = nullptr;
    archiveListSetting.clear();
    invalidationFileSetting.clear();
}
}

namespace fnv_00af6340 {
// PC faster path for a caller with a lookup name and a disk-layout record.
// Resolve the owning archive by its indexes, not by reinterpreting a record
// pointer as a 32-bit address.
ArchiveFile* ArchiveManager_GetFileByFileEntry(int archiveTypeIndex, BSFileEntry* record, unsigned buffer, const char* name)
{
    if (!record)
        return nullptr;
    if (name && *name)
    {
        unsigned dir, file;
        const auto archive = GetArchiveMatch(name, FnvStartup::BsaAutoType, dir, file);
        return archive ? archive->OpenFile(dir, file, buffer, name) : nullptr;
    }
    if (archiveTypeIndex < 0 || archiveTypeIndex >= 9)
        return nullptr;
    const auto hash = FnvStartup::BsaHashWords(
        (unsigned(record->cFirst) << 24) | (unsigned(record->cLength) << 16) |
        (unsigned(record->cSecondToLast) << 8) | record->cLast, record->uiCRC);
    NiPointer<Archive> result;
    std::string path;
    {
        const std::lock_guard<std::mutex> guard(ArchiveListLock());
        for (auto* node = DAT_011f8160; node && !result; node = node->next)
        {
            auto& archive = *node->item;
            const FnvStartup::ArchiveGuard lock(archive);
            if (!archive.pDirectories ||
                !archive.m_ppuiFileNameOffsets || !archive.m_pFileNames ||
                !archive.m_puiDirectoryNameOffsets || !archive.m_pDirectoryNames)
                continue;
            for (unsigned d = 0; d < archive.GetDirectoryCount(); ++d)
            {
                const auto& folder = archive.pDirectories[d];
                const auto i = FnvStartup::BsaFindHash(folder.m_pFiles, folder.m_uiCount, hash, EntryHash);
                if (i == folder.m_uiCount || folder.m_pFiles[i].m_uiFileOffset != record->iOffset ||
                    folder.m_pFiles[i].m_uiCount != record->iSize)
                    continue;
                path = archive.m_pDirectoryNames + archive.m_puiDirectoryNameOffsets[d];
                if (!path.empty())
                    path += '\\';
                path += archive.m_pFileNames + archive.m_ppuiFileNameOffsets[d][i];
                result = &archive;
                break;
            }
        }
    }
    return result ? OpenArchiveRecord(*result, record->iSize, record->iOffset, buffer, path.c_str()) : nullptr;
}
}

BSFile* FnvStartup::OpenQueuedArchiveFile(int type, BSFileEntry* entry, unsigned size)
{
    return fnv_00af6340::ArchiveManager_GetFileByFileEntry(type, entry, size, nullptr);
}

// A task can outlive a world reset. The disk-format entry is 16 bytes on
// both targets; ArchiveEntry itself also represents folders with pointers.
bool FnvStartup::CopyArchiveEntry(const char* path, unsigned type, BSFileEntry& out, unsigned char& index)
{
    unsigned dir, file;
    auto owner = GetArchiveMatch(path, type, dir, file);
    if (!owner)
        return false;
    const ArchiveGuard guard(*owner);
    const auto& record = owner->pDirectories[dir].m_pFiles[file];
    const auto hash = EntryHash(record);
    out.cLast = static_cast<unsigned char>(hash);
    out.cSecondToLast = static_cast<unsigned char>(hash >> 8);
    out.cLength = static_cast<unsigned char>(hash >> 16);
    out.cFirst = static_cast<unsigned char>(hash >> 24);
    out.uiCRC = static_cast<unsigned>(hash >> 32);
    out.iOffset = record.m_uiFileOffset;
    out.iSize = record.m_uiCount;
    index = static_cast<unsigned char>(4 + owner->m_uiID);
    return true;
}
