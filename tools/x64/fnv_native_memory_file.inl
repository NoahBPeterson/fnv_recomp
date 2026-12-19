// MemoryManagerFile's native MSVC vtable and BSSystemFile behavior.
// PC 0x008783c0 uses access 1, open mode 2, async false (the Win32
// equivalents are read/write, CREATE_ALWAYS and synchronous I/O).
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "MemoryManagerFile.h"

MemoryManagerFile::MemoryManagerFile(const char* path)
    : handle(::CreateFileA(path, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                          CREATE_ALWAYS, FILE_FLAG_SEQUENTIAL_SCAN, nullptr)) {}

MemoryManagerFile::~MemoryManagerFile()
{
    if (handle != INVALID_HANDLE_VALUE)
        ::CloseHandle(handle);
}

int MemoryManagerFile::Read(void* data, unsigned size)
{
    DWORD count = 0;
    return ::ReadFile(handle, data, size, &count, nullptr) ? static_cast<int>(count) : 0;
}

int MemoryManagerFile::Write(const void* data, unsigned size)
{
    DWORD count = 0;
    return ::WriteFile(handle, data, size, &count, nullptr) ? static_cast<int>(count) : 0;
}

int MemoryManagerFile::Size()
{
    LARGE_INTEGER bytes{};
    return ::GetFileSizeEx(handle, &bytes) ? static_cast<int>(bytes.QuadPart) : 0;
}

void MemoryManagerFile::Seek(int absolute)
{
    LARGE_INTEGER position{};
    position.QuadPart = absolute;
    ::SetFilePointerEx(handle, position, nullptr, FILE_BEGIN);
}
