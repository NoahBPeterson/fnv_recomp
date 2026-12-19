// PC TESDataHandler::BuildFileList (0x004624b0). Keep the retail ordering:
// masters before plugins, then last-write time with required masters moved up.
#include <memory>
#include "TES_RETURN_CODE.h"

namespace {
struct FileSearch
{
    HANDLE handle;
    ~FileSearch() { if (handle != INVALID_HANDLE_VALUE) FindClose(handle); }
};

bool NativePluginPath(char (&path)[MAX_PATH], const char* directory, const char* name)
{
    return !strcpy_s(path, directory) && !strcat_s(path, name);
}

void InsertByMasterAndDate(BSSimpleList<TESFile*>* head, TESFile* file)
{
    auto* node = head;
    auto* previous = head;
    while (node && node->m_item)
    {
        auto* current = node->m_item;
        const bool sameType = current->IsMasterFile() == file->IsMasterFile();
        if ((!sameType && file->IsMasterFile()) ||
            (sameType && CompareFileTime(&current->m_FileInfo.ftLastWriteTime, &file->m_FileInfo.ftLastWriteTime) >= 0))
        {
            node->AddHead(file);
            return;
        }
        previous = node;
        node = node->m_pkNext;
    }
    previous->AddTail(file);
}
}

bool TESDataHandler::BuildFileList(const char* directory)
{
    if (!directory || !*directory)
        return false;
    char pattern[MAX_PATH];
    if (!NativePluginPath(pattern, directory, "*.esm"))
        return false;
    AutoMemContext context(0x16, true, __FILE__, __LINE__);
    auto* files = GetFileList();
    for (auto* node = files; node && node->m_item;)
    {
        auto* file = node->m_item;
        if (file->ReadTESInfo() != TES_RETURN_CODE_TES_ERROR_NONE)
        {
            files->Remove(file);
            delete file;
            node = files;
        }
        else
        {
            file->CloseTESFile();
            node = node->m_pkNext;
        }
    }

    const char* extensions[] = {"*.esm", "*.esp"};
    for (const char* extension : extensions)
    {
        if (!NativePluginPath(pattern, directory, extension))
            return false;
        WIN32_FIND_DATAA data{};
        FileSearch search{FindFirstFileA(pattern, &data)};
        if (search.handle == INVALID_HANDLE_VALUE)
            continue;
        do
        {
            if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || data.nFileSizeHigh ||
                !data.nFileSizeLow || GetListFile(data.cFileName))
                continue;
            std::unique_ptr<TESFile> entry(new TESFile(directory, data.cFileName, NiFile::READ_ONLY));
            if (entry->m_lastError != TES_RETURN_CODE_TES_ERROR_NONE)
                continue;
            char stem[MAX_PATH];
            strcpy_s(stem, data.cFileName);
            if (char* dot = strrchr(stem, '.'))
                *dot = '\0';
            if (const int dlc = GetDLCIndex(static_cast<const char*>(stem)))
                cDLCFlags = static_cast<char>(cDLCFlags | (1 << (dlc - 1)));
            if (strlen(stem) + 4 < sizeof stem && !strcat_s(stem, ".NAM") &&
                NativePluginPath(pattern, directory, stem))
            {
                BSFile nam(pattern, NiFile::READ_ONLY, 0x100, true);
                if (nam.Open(true, true))
                {
                    char summary[0x101]{};
                    nam.ReadRawData(summary, sizeof summary - 1);
                    entry->cSummary.Set(summary);
                    entry->SetChecked(true);
                    entry->bCached = true; // 0x00462e60; used by the DLC-only compile pass.
                }
            }
            InsertByMasterAndDate(files, entry.get());
            entry.release();
        } while (FindNextFileA(search.handle, &data));
    }

    FnvStartup::MountUpdateArchive();
    // The matched method moves each required master ahead of its users.
    // Bound the passes by the list length so a circular dependency fails
    // instead of leaving startup in a loop.
    unsigned count = 0;
    for (const auto* node = files; node && node->m_item; node = node->m_pkNext)
        ++count;
    bool moved;
    do
    {
        moved = false;
        for (auto* node = files; node && node->m_item; node = node->m_pkNext)
        {
            auto* file = node->m_item;
            if (!file->IsMasterFile())
                continue;
            file->GenIndexTable(files, false);
            for (unsigned i = 1; i <= file->GetIndexCount(); ++i)
            {
                auto* required = file->GetMasterFile(i);
                if (!required || required == file)
                    continue;
                for (auto* later = node->m_pkNext; later; later = later->m_pkNext)
                    if (later->m_item == required)
                    {
                        node->Remove(required);
                        node->AddHead(required);
                        moved = true;
                        break;
                    }
            }
        }
    } while (moved && --count);
    if (moved)
        return false;
    for (auto* node = files; node && node->m_item; node = node->m_pkNext)
        node->m_item->GenIndexTable(files, false);
    CloseAllTES();
    return true;
}
