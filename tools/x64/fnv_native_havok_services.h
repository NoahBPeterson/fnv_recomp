#pragma once

#include "fnv_native_havok_base.h"
#include "hkStreamReader.h"
#include "hkMemoryAllocator.h"

class hkStreamWriter;

namespace FnvHavok {
hkError* CreateDefaultError(ErrorReport, void*);
hkFileSystem* CreateNativeFileSystem();
hkStreamReader* OpenFileReader(const char*);
hkStreamWriter* OpenFileWriter(const char*);

struct DirectoryEntry {
    char* name;
    unsigned modified;
    unsigned flags;
};
struct DirectoryOutput {
    DirectoryEntry* entries = nullptr;
    int count = 0;
    int capacityFlags = static_cast<int>(0x80000000U);
    hkMemoryAllocator* allocator = nullptr;
};
int ListHavokDirectory(const char* path, DirectoryOutput& output);
void ClearHavokDirectory(DirectoryOutput&) noexcept;
}
