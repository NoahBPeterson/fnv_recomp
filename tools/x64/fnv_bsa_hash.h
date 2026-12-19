#pragma once

#include <cstdint>
#include <string>

namespace FnvStartup {

using BsaHash = std::uint64_t;
constexpr unsigned BsaAutoType = 0xffff;
constexpr unsigned BsaInvalidated = 0x80000000u;
constexpr unsigned BsaDataOffsetMask = 0x7fffffffu;

inline BsaHash BsaHashWords(unsigned low, unsigned high)
{
    return (static_cast<BsaHash>(high) << 32) | low;
}

inline unsigned char BsaLower(unsigned char value)
{
    return value >= 'A' && value <= 'Z' ? static_cast<unsigned char>(value + 'a' - 'A') : value;
}

inline std::string BsaNormalize(std::string text)
{
    for (auto& c : text)
        c = c == '/' ? '\\' : static_cast<char>(BsaLower(static_cast<unsigned char>(c)));
    return text;
}

// BSHash::Create (0x00afd4e0). The extension order is the original PC table
// at 0x011acfbc; its index selects the three extension-marker bits.
inline BsaHash BsaHashName(const std::string& name, const std::string& ext = {})
{
    if (name.empty())
        return 0;
    std::uint32_t center = 0;
    for (size_t i = 1; i + 2 < name.size(); ++i)
        center = center * 0x1003fu + BsaLower(static_cast<unsigned char>(name[i]));
    std::uint32_t extension = 0;
    for (const auto c : ext)
        extension = extension * 0x1003fu + BsaLower(static_cast<unsigned char>(c));

    constexpr const char* extensions[] = {".nif", ".kf", ".dds", ".wav", ".adp"};
    const auto lowerExt = BsaNormalize(ext);
    unsigned marker = 0;
    for (unsigned i = 0; i < sizeof(extensions) / sizeof(*extensions); ++i)
        if (lowerExt == extensions[i])
        {
            marker = i + 1;
            break;
        }

    const unsigned first = (BsaLower(static_cast<unsigned char>(name.front())) + ((marker << 5) & 0x80)) & 0xff;
    const unsigned last = (BsaLower(static_cast<unsigned char>(name.back())) + ((marker << 6) & 0x80)) & 0xff;
    const unsigned penultimate = ((name.size() > 2 ? BsaLower(static_cast<unsigned char>(name[name.size() - 2])) : 0) +
                                 ((marker << 7) & 0x80)) & 0xff;
    const unsigned fingerprint = (first << 24) | (static_cast<unsigned>(name.size() & 0xff) << 16) |
                                 (penultimate << 8) | last;
    return BsaHashWords(fingerprint, center + extension);
}

// ArchiveManager::GetArchiveTypeFromFileExtension (0x00af7db0). Unlike the
// original binary search, this small read-only table does not need startup sorting.
inline unsigned BsaArchiveType(const std::string& extension)
{
    constexpr struct { const char* ext; unsigned type; } types[] = {
        {".kf", 1}, {".nif", 1}, {".egm", 1}, {".egt", 1}, {".tri", 1}, {".cmp", 1}, {".lst", 1}, {".dtl", 1},
        {".dds", 2}, {".tai", 2}, {".tga", 2}, {".bmp", 2}, {".wav", 8}, {".ogg", 16}, {".lip", 16},
        {".xml", 4}, {".txt", 4}, {".spt", 64}, {".fnt", 128}, {".tex", 128},
        {".vso", 32}, {".pso", 32}, {".vsh", 32}, {".psh", 32}, {".lsl", 32}, {".h", 32},
    };
    const auto ext = BsaNormalize(extension);
    for (const auto& entry : types)
        if (ext == entry.ext)
            return entry.type;
    return 0x100;
}

struct BsaPath {
    std::string relative;
    std::string directory;
    std::string stem;
    std::string extension;
    BsaHash folder = 0;
    BsaHash file = 0;

    bool Parse(const char* raw)
    {
        if (!raw || !raw[0] || raw[1] == ':')
            return false;
        relative = BsaNormalize(raw);
        if (relative[0] == '\\')
            relative.erase(0, 1);
        if (relative.compare(0, 5, "data\\") == 0)
            relative.erase(0, 5);
        if (relative.empty() || relative.back() == '\\' || relative.size() >= 260)
            return false;
        const auto sep = relative.find_last_of('\\');
        directory = sep == std::string::npos ? std::string() : relative.substr(0, sep);
        const auto first = sep == std::string::npos ? 0 : sep + 1;
        const auto dot = relative.find_last_of('.');
        if (dot != std::string::npos && dot >= first)
        {
            stem = relative.substr(first, dot - first);
            extension = relative.substr(dot);
        }
        else
        {
            stem = relative.substr(first);
            extension.clear();
        }
        folder = BsaHashName(directory);
        file = BsaHashName(stem, extension);
        return true;
    }
};

// PC BSA v103/v104 folder and file records are ordered by the full 64-bit hash.
template<class Record, class ExtractHash>
inline unsigned BsaFindHash(const Record* records, unsigned count, BsaHash key, ExtractHash extract)
{
    if (!records)
        return count;
    unsigned first = 0;
    unsigned last = count;
    while (first < last)
    {
        const auto middle = first + (last - first) / 2;
        if (extract(records[middle]) < key)
            first = middle + 1;
        else
            last = middle;
    }
    return first < count && extract(records[first]) == key ? first : count;
}

}
