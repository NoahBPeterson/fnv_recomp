#include "fnv_bsa_hash.h"
#include "fnv_bsa_record.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <vector>

using namespace FnvStartup;

namespace {
struct BsaDiskHeader {
    std::uint32_t tag, version, offset, flags, folders, files, folderNameBytes, fileNameBytes, types;
};
static_assert(sizeof(BsaDiskHeader) == 36, "on-disk header layout");

BsaHash HashOf(const BsaRecord& record) { return BsaHashWords(record.hashLow, record.hashHigh); }

bool Read(std::ifstream& bsa, void* data, size_t bytes)
{
    return bytes == 0 || static_cast<bool>(bsa.read(static_cast<char*>(data), static_cast<std::streamsize>(bytes)));
}

bool VerifyHashes(const char* path)
{
    std::ifstream bsa(path, std::ios::binary | std::ios::ate);
    const std::streamoff size = bsa.tellg();
    if (size < static_cast<std::streamoff>(sizeof(BsaDiskHeader)))
        return false;
    bsa.seekg(0);
    BsaDiskHeader header{};
    if (!Read(bsa, &header, sizeof(header)) || header.tag != 0x415342 || header.version != 104 ||
        header.offset != sizeof(header) || (header.flags & 3) != 3)
        return false;
    const auto fileSize = static_cast<std::uint64_t>(size);
    const auto required = static_cast<std::uint64_t>(header.offset) +
        (static_cast<std::uint64_t>(header.folders) + header.files) * sizeof(BsaRecord) +
        header.folders + header.fileNameBytes;
    if (required > fileSize)
        return false;

    std::vector<BsaRecord> folders(header.folders);
    if (!Read(bsa, folders.data(), folders.size() * sizeof(BsaRecord)))
        return false;
    struct Folder { std::string name; std::vector<BsaRecord> files; };
    std::vector<Folder> index(header.folders);
    unsigned filesRemaining = header.files;
    for (unsigned i = 0; i < header.folders; ++i)
    {
        const auto& disk = folders[i];
        auto& folder = index[i];
        unsigned char length = 0;
        if (disk.countOrSize > filesRemaining ||
            static_cast<std::uint64_t>(bsa.tellg()) + header.fileNameBytes != disk.offset ||
            !Read(bsa, &length, 1))
            return false;
        char name[256]{};
        if (!Read(bsa, name, length) || (length && name[length - 1] != '\0'))
            return false;
        folder.name = name;
        const auto key = BsaHashName(BsaNormalize(folder.name));
        if (key != HashOf(disk) || BsaFindHash(folders.data(), header.folders, key, HashOf) > i)
            return false;
        folder.files.resize(disk.countOrSize);
        if (!Read(bsa, folder.files.data(), folder.files.size() * sizeof(BsaRecord)))
            return false;
        filesRemaining -= disk.countOrSize;
    }
    if (filesRemaining)
        return false;
    const auto namesOffset = static_cast<std::uint64_t>(bsa.tellg());
    if (namesOffset + header.fileNameBytes > fileSize)
        return false;
    std::string names(header.fileNameBytes, '\0');
    if (!names.empty() && !Read(bsa, &names[0], names.size()))
        return false;
    size_t first = 0;
    for (const auto& folder : index)
    {
        for (unsigned i = 0; i < folder.files.size(); ++i)
        {
            const auto last = names.find('\0', first);
            if (last == names.npos || last == first)
                return false;
            const auto name = names.substr(first, last - first);
            first = last + 1;
            const auto full = folder.name.empty() ? name : folder.name + '\\' + name;
            BsaPath key;
            const auto count = static_cast<unsigned>(folder.files.size());
            if (!key.Parse(full.c_str()) || key.file != HashOf(folder.files[i]) ||
                BsaFindHash(folder.files.data(), count, key.file, HashOf) > i)
                return false;
        }
    }
    if (!std::all_of(names.begin() + static_cast<std::ptrdiff_t>(first), names.end(), [](char c) { return c == 0; }))
        return false;
    std::printf("%s: %u folder hashes and %u file hashes match.\n", path, header.folders, header.files);
    return true;
}
}

int main(int argc, char** argv)
{
    static_assert(sizeof(void*) == 8, "AMD64 test");
    BsaPath key;
    // These keys are from the v104 release archive indexes.
    if (!key.Parse(".\\x.txt") || key.stem != "x" || key.extension != ".txt" ||
        !key.Parse("Data/MENUS/Tutorial_Menu.XML") || key.folder != 0x006519496d057573ull ||
        key.file != 0x04b1d76e740d6e75ull || BsaArchiveType(key.extension) != 4 ||
        !key.Parse("dummy.dds") || key.folder != 0 || key.file != 0x8e50c6fd6405edf9ull ||
        BsaArchiveType(key.extension) != 2 || BsaArchiveType(".KF") != 1 || BsaArchiveType(".zzz") != 0x100 ||
        key.Parse("C:\\invalid") || key.Parse("") || key.Parse("Data\\"))
        return 1;
    const BsaRecord records[] = {{4, 0, 1, 0}, {8, 0, 1, 0}, {1, 1, 1, 0}};
    if (BsaFindHash(records, 3, 4, HashOf) != 0 || BsaFindHash(records, 3, 8, HashOf) != 1 ||
        BsaFindHash(records, 3, 0x100000001ull, HashOf) != 2 || BsaFindHash(records, 3, 7, HashOf) != 3 ||
        BsaFindHash(records, 3, 0x100000002ull, HashOf) != 3)
        return 2;
    for (int arg = 1; arg < argc; ++arg)
        if (!VerifyHashes(argv[arg]))
        {
            std::fprintf(stderr, "BSA index did not match: %s\n", argv[arg]);
            return 3;
        }
    std::puts("BSA hash and index lookup checks passed.");
    return 0;
}
