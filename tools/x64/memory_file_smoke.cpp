#include "MemoryManagerFile.h"
#include <cstdio>
#include <cstring>

int main()
{
    static_assert(sizeof(void*) == 8, "AMD64 smoke expected");
    constexpr char name[] = "ExitData-test.mhd";
    constexpr char expected[] = "native memory file";
    constexpr unsigned bytes = sizeof(expected) - 1;
    {
        MemoryManagerFile file(name);
        IMemoryManagerFile& stream = file;
        char result[bytes]{};
        if (stream.Size() || stream.Write(expected, bytes) != bytes || stream.Size() != bytes)
            return 1;
        stream.Seek(0);
        if (stream.Read(result, bytes) != bytes || std::memcmp(result, expected, bytes) || stream.Read(result, bytes))
            return 2;
    }
    {
        // Opening an existing diagnostic file truncates it, as in the PC build.
        MemoryManagerFile file(name);
        if (file.Size())
            return 3;
    }
    if (std::remove(name) != 0)
        return 4;
    MemoryManagerFile invalid("missing-directory\\test.mhd");
    if (invalid.Size() || invalid.Write(expected, bytes))
        return 5;
    std::puts("AMD64 memory file: native write, seek, read, truncate, close, and failure path passed");
    return 0;
}
