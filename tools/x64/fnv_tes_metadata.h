#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "FormRecordHeader.h"
#include "TESFileHeader.h"

namespace FnvTES {
constexpr std::uint32_t Tag(char a, char b, char c, char d)
{
    return std::uint32_t(a) | std::uint32_t(b) << 8 | std::uint32_t(c) << 16 | std::uint32_t(d) << 24;
}
constexpr auto TES4 = Tag('T', 'E', 'S', '4');
constexpr auto GRUP = Tag('G', 'R', 'U', 'P');
constexpr auto TOFT = Tag('T', 'O', 'F', 'T');
constexpr auto HEDR = Tag('H', 'E', 'D', 'R');
constexpr auto XXXX = Tag('X', 'X', 'X', 'X');
constexpr unsigned Compressed = 0x40000;
constexpr unsigned RecordBytes = 24;
constexpr unsigned ChunkBytes = 6;
static_assert(sizeof(FormRecordHeader) == RecordBytes, "TES records have a fixed disk header");
static_assert(sizeof(TESFileHeader) == 12, "HEDR has a fixed disk layout");

// Retail iteration enters both GRUP and TOFT after the fixed header.
constexpr bool IsContainer(unsigned tag) { return tag == GRUP || tag == TOFT; }
constexpr unsigned AdvanceRecord(const FormRecordHeader& record)
{
    return IsContainer(record.form) ? 0 : record.length;
}
// 0x004695a0. The PC startup path leaves these ESM groups on disk
// for deferred cell loading; plugins are traversed without that filter.
constexpr bool FormGroupLoadsAtStartup(const FormRecordHeader& group, bool isMaster)
{
    return !isMaster || (group.iFormID != 4 && group.iFormID != 5 && group.iFormID != 9);
}

inline bool NextGroupOffset(const FormRecordHeader& group, unsigned offset, unsigned fileSize, unsigned& next)
{
    if (group.form != GRUP || group.length < RecordBytes || offset > fileSize || group.length > fileSize - offset)
        return false;
    next = offset + group.length;
    return true;
}
constexpr unsigned MapFormId(unsigned id, unsigned compileIndex)
{
    const auto local = id & 0x00ffffffu;
    return local != 0 && local <= 0x7ff ? local : (compileIndex << 24) | local;
}

inline std::uint64_t ReadInteger(const unsigned char* bytes, unsigned count, bool bigEndian)
{
    std::uint64_t result = 0;
    for (unsigned index = 0; index != count; ++index)
        result |= std::uint64_t(bytes[index]) << (8 * (bigEndian ? count - index - 1 : index));
    return result;
}

template<class Stream>
bool Seek(Stream& file, unsigned position)
{
    // BSFile::Seek accepts a signed distance. TESFile keeps unsigned on-disk offsets.
    constexpr unsigned maxDelta = 0x7fffffffu;
    file.Seek(static_cast<int>(position > maxDelta ? maxDelta : position), SEEK_SET);
    for (unsigned remainder = position > maxDelta ? position - maxDelta : 0; remainder;)
    {
        const unsigned step = remainder > maxDelta ? maxDelta : remainder;
        file.Seek(static_cast<int>(step), SEEK_CUR);
        remainder -= step;
    }
    return file.GetFilePosition() == position;
}

template<class Stream>
bool ReadRecord(Stream& file, bool bigEndian, FormRecordHeader& record)
{
    unsigned char bytes[RecordBytes];
    if (file.ReadRawData(bytes, sizeof bytes) != sizeof bytes)
        return false;
    record = {
        static_cast<unsigned>(ReadInteger(bytes, 4, bigEndian)),
        static_cast<unsigned>(ReadInteger(bytes + 4, 4, bigEndian)),
        static_cast<unsigned>(ReadInteger(bytes + 8, 4, bigEndian)),
        static_cast<unsigned>(ReadInteger(bytes + 12, 4, bigEndian)),
        static_cast<unsigned>(ReadInteger(bytes + 16, 4, bigEndian)),
        static_cast<unsigned short>(ReadInteger(bytes + 20, 2, bigEndian)),
        static_cast<unsigned short>(ReadInteger(bytes + 22, 2, bigEndian))
    };
    return true;
}

template<class Stream>
bool ReadChunk(Stream& file, bool bigEndian, unsigned& tag, unsigned& size)
{
    unsigned char bytes[ChunkBytes];
    if (file.ReadRawData(bytes, sizeof bytes) != sizeof bytes)
        return false;
    tag = static_cast<unsigned>(ReadInteger(bytes, 4, bigEndian));
    size = static_cast<unsigned>(ReadInteger(bytes + 4, 2, bigEndian));
    return true;
}

struct Metadata
{
    FormRecordHeader record{};
    TESFileHeader header{1.34f, 0, 0x800};
    std::string creator;
    std::string description;
    std::vector<std::string> masterNames;
    std::vector<std::uint64_t> masterSizes;
    bool bigEndian = false;
    bool grouped = false;
};

// The TES4 metadata record is not a game form. Read it without treating
// legacy offsets as a TESFile layout or invoking form factories while scanning.
template<class Stream>
bool ReadMetadata(Stream& file, unsigned fileSize, Metadata& result)
{
    if (!Seek(file, 0) || !ReadRecord(file, false, result.record))
        return false;
    result.bigEndian = result.record.form == Tag('4', 'S', 'E', 'T');
    if (result.bigEndian && (!Seek(file, 0) || !ReadRecord(file, true, result.record)))
        return false;
    if (result.record.form != TES4 || (result.record.flags & Compressed) ||
        fileSize < RecordBytes || result.record.length > fileSize - RecordBytes)
        return false;

    const unsigned end = RecordBytes + result.record.length;
    unsigned offset = RecordBytes;
    bool hasHeader = false;
    while (offset < end)
    {
        unsigned tag, size;
        if (end - offset < ChunkBytes || !ReadChunk(file, result.bigEndian, tag, size))
            return false;
        offset += ChunkBytes;
        if (tag == XXXX)
        {
            unsigned char extended[4];
            if (size != sizeof extended || end - offset < sizeof extended + ChunkBytes ||
                file.ReadRawData(extended, sizeof extended) != sizeof extended ||
                !ReadChunk(file, result.bigEndian, tag, size))
                return false;
            size = static_cast<unsigned>(ReadInteger(extended, sizeof extended, result.bigEndian));
            offset += sizeof extended + ChunkBytes;
        }
        if (size > end - offset)
            return false;
        switch (tag)
        {
        case HEDR:
        {
            unsigned char bytes[sizeof(TESFileHeader)];
            if (size != sizeof bytes || file.ReadRawData(bytes, size) != size)
                return false;
            const auto version = static_cast<std::uint32_t>(ReadInteger(bytes, 4, result.bigEndian));
            std::memcpy(&result.header.m_fRecordValue, &version, sizeof version);
            result.header.m_uiFileRecordTotal = static_cast<unsigned>(ReadInteger(bytes + 4, 4, result.bigEndian));
            result.header.m_uiThirdUnsignedValue = static_cast<unsigned>(ReadInteger(bytes + 8, 4, result.bigEndian));
            hasHeader = true;
            break;
        }
        case Tag('C', 'N', 'A', 'M'):
        case Tag('S', 'N', 'A', 'M'):
        case Tag('M', 'A', 'S', 'T'):
        {
            const bool master = tag == Tag('M', 'A', 'S', 'T');
            // The retail reader caps author/description reads at 512 bytes.
            const unsigned length = !master && size > 512 ? 511 : size;
            if (master && (size == 0 || size > 260 || result.masterNames.size() == 255))
                return false;
            std::string text(length, '\0');
            if (length && file.ReadRawData(&text[0], length) != length)
                return false;
            const auto terminator = text.find('\0');
            if (terminator != std::string::npos)
                text.resize(terminator);
            if (master)
            {
                if (text.empty())
                    return false;
                result.masterNames.push_back(text);
            }
            else
                (tag == Tag('C', 'N', 'A', 'M') ? result.creator : result.description) = text;
            break;
        }
        case Tag('D', 'A', 'T', 'A'):
        {
            unsigned char bytes[8];
            if (size != sizeof bytes || result.masterSizes.size() == 255 ||
                file.ReadRawData(bytes, size) != size)
                return false;
            result.masterSizes.push_back(ReadInteger(bytes, sizeof bytes, result.bigEndian));
            break;
        }
        default:
            break;
        }
        offset += size;
        if (file.GetFilePosition() != offset && !Seek(file, offset))
            return false;
    }

    // Inspect the first data record, skipping additional file-header records
    // and ignored records as ReadTESInfo does before rewinding.
    while (offset < fileSize)
    {
        FormRecordHeader following{};
        if (fileSize - offset < RecordBytes || !ReadRecord(file, result.bigEndian, following))
            return false;
        if (following.form == GRUP)
        {
            result.grouped = true;
            return hasHeader;
        }
        if (following.form != TES4 && !(following.flags & 0x1000))
            return hasHeader;
        if (following.length > fileSize - offset - RecordBytes)
            return false;
        offset += RecordBytes + following.length;
        if (!Seek(file, offset))
            return false;
    }
    result.grouped = true;
    return hasHeader;
}
}
