// Read and seek the PC BSA payload represented by a BSFileEntry. Each
// stream owns a read-only CRT handle, so readers never share a file cursor.
#pragma pack(push, 8)
#include <algorithm>
#include <cstdint>
#include <memory>
#include <mutex>
#include <new>
#include <string>
#include <vector>
#include "zlib.h"
#pragma pack(pop)

namespace FnvStartup {
ArchiveGuard::ArchiveGuard(Archive& value) : archive(value) { archive.Lock(); }
ArchiveGuard::~ArchiveGuard() { archive.Unlock(); }

namespace {
constexpr unsigned StoredSizeMask = 0x3fffffffu;
constexpr unsigned CompressionOverride = 0x40000000u;
constexpr unsigned ArchiveCompressed = 0x4u;
constexpr unsigned EmbeddedNames = 0x100u;
constexpr unsigned DefaultReadBuffer = 64 * 1024;
constexpr unsigned MaxInputBuffer = 2 * 1024 * 1024;

unsigned ClampArchiveSeek(unsigned current, unsigned size, int offset, int origin)
{
    std::int64_t position;
    switch (origin)
    {
    case SEEK_SET: position = offset; break;
    case SEEK_CUR: position = static_cast<std::int64_t>(current) + offset; break;
    case SEEK_END: position = static_cast<std::int64_t>(size) -
        (offset < 0 ? -static_cast<std::int64_t>(offset) : offset); break;
    default: return current;
    }
    return position <= 0 ? 0 : position >= size ? size : static_cast<unsigned>(position);
}
}

struct ArchiveInflater
{
    z_stream stream{};
    std::vector<unsigned char> input;
    std::uint64_t start = 0;
    unsigned left = 0;
    unsigned trailer = 0;
    unsigned long checksum = 1;
    bool finished = false;

    ~ArchiveInflater() { if (stream.state) inflateEnd(&stream); }

    bool Initialize(FILE* file, std::uint64_t offset, unsigned bytes, unsigned buffer)
    {
        start = offset;
        left = bytes;
        unsigned char adler[4];
        if (bytes < 6 || FnvOei::Seek(file, offset + bytes - sizeof(adler), SEEK_SET) ||
            FnvOei::Read(adler, sizeof(adler), file) != sizeof(adler) || FnvOei::Seek(file, offset, SEEK_SET))
            return false;
        trailer = (unsigned(adler[0]) << 24) | (unsigned(adler[1]) << 16) |
                  (unsigned(adler[2]) << 8) | unsigned(adler[3]);
        const unsigned requested = !buffer || buffer == 0xffffffffu ? DefaultReadBuffer : buffer;
        input.resize((std::min)(bytes, (std::min)(requested, MaxInputBuffer)));
        // The PC fork of zlib uses the reserved field to track ownership.
        // A zero-initialized stream lets inflateInit allocate its own state.
        return !input.empty() && inflateInit(&stream) == Z_OK;
    }

    bool Restart(FILE* file, unsigned bytes)
    {
        if (FnvOei::Seek(file, start, SEEK_SET) || inflateReset(&stream) != Z_OK)
            return false;
        stream.avail_in = 0;
        stream.next_in = nullptr;
        checksum = 1;
        left = bytes;
        finished = false;
        return true;
    }

    bool Refill(FILE* file)
    {
        if (stream.avail_in || !left)
            return true;
        const auto bytes = (std::min)(left, static_cast<unsigned>(input.size()));
        if (FnvOei::Read(input.data(), bytes, file) != bytes)
            return false;
        stream.next_in = input.data();
        stream.avail_in = bytes;
        left -= bytes;
        return true;
    }

    bool ValidEnd(unsigned expected) const
    {
        // The retail zlib fork disables its running checksum and consumes
        // the trailer without checking it. Compare our own Adler-32.
        return stream.total_out == expected && !left && !stream.avail_in && checksum == trailer;
    }

    bool Read(FILE* file, void* data, unsigned count, unsigned expected, unsigned& read)
    {
        unsigned char discard[4096];
        read = 0;
        while (read < count && !finished)
        {
            if (!Refill(file))
                return false;
            auto bytes = count - read;
            if (!data)
                bytes = (std::min)(bytes, static_cast<unsigned>(sizeof(discard)));
            auto* chunk = data ? static_cast<unsigned char*>(data) + read : discard;
            stream.next_out = chunk;
            stream.avail_out = bytes;
            const auto before = stream.avail_in;
            const auto status = inflate(&stream, Z_NO_FLUSH);
            const auto produced = bytes - stream.avail_out;
            if (produced)
                checksum = adler32(checksum, chunk, produced);
            read += produced;
            if (status == Z_STREAM_END)
            {
                finished = true;
                return ValidEnd(expected);
            }
            if (status != Z_OK || (!produced && before == stream.avail_in))
                return false;
        }
        return read == count;
    }

    bool VerifyEnd(FILE* file, unsigned expected)
    {
        // A request ending on the last payload byte may have filled the
        // output buffer before zlib consumed the trailer/checksum.
        unsigned char surplus{};
        while (!finished)
        {
            if (!Refill(file))
                return false;
            stream.next_out = &surplus;
            stream.avail_out = 1;
            const auto before = stream.avail_in;
            const auto status = inflate(&stream, Z_NO_FLUSH);
            if (!stream.avail_out)
                return false;
            if (status == Z_STREAM_END)
            {
                finished = true;
                break;
            }
            if (status != Z_OK || before == stream.avail_in)
                return false;
        }
        return ValidEnd(expected);
    }
};
}

// 0x00afb300. Archive offsets are fixed-width records; widen before seeking
// or adding the encoded filename. The payload handle is owned by BSFile.
ArchiveFile::ArchiveFile(const char* name, Archive* archive, unsigned offset, unsigned size, int buffer)
    : BSFile(name, READ_ONLY, static_cast<unsigned>(buffer), false),
      m_pArchive(archive), m_uiFileIndex(offset), storedLength(0)
{
    m_bGood = false;
    if (!archive)
        return;
    archive->IncRefCount();
    // 00afb37c: an entry supplied without a name is valid.
    if ((name && *name && !pFileName[0]) || !size || fopen_s(&m_pFile, archive->pFileName, "rb"))
        return;
    if (FnvOei::Seek(m_pFile, 0, SEEK_END))
        return;
    const auto length = _ftelli64(m_pFile);
    if (length < 0 || static_cast<std::uint64_t>(offset) + size > static_cast<std::uint64_t>(length) ||
        FnvOei::Seek(m_pFile, offset, SEEK_SET))
        return;
    if (archive->GetVersion() >= 104 && archive->HasArchiveFlag(FnvStartup::EmbeddedNames))
    {
        const int bytes = fgetc(m_pFile);
        // 00afb490: the embedded name supersedes the optional caller name.
        if (bytes == EOF || static_cast<unsigned>(bytes) >= size ||
            static_cast<unsigned>(bytes) >= sizeof(pFileName) ||
            FnvOei::Read(pFileName, bytes, m_pFile) != static_cast<unsigned>(bytes))
            return;
        pFileName[bytes] = '\0';
        offset += bytes + 1;
        size -= bytes + 1;
    }
    m_uiFileIndex = offset;
    storedLength = m_uiValueId = m_uiFileSize = size;
    m_bGood = m_bIsOpen = true;
}

ArchiveFile::~ArchiveFile()
{
    if (m_pArchive)
        m_pArchive->DecRefCount();
}
bool ArchiveFile::Open(bool, bool) { return m_bGood && m_pFile; }
bool ArchiveFile::Exist() { return Open(false, false); }
unsigned ArchiveFile::GetSize() { return m_uiFileSize; }
unsigned ArchiveFile::WriteRawData(const void*, unsigned) { return 0; } // Archive entries are read-only.
void ArchiveFile::SetEndianSwap(bool swap) { BSFile::SetEndianSwap(swap); }
void ArchiveFile::Seek(int offset, int origin)
{
    if (!Open(false, false))
        return;
    const auto position = FnvStartup::ClampArchiveSeek(m_uiBufferSize, m_uiFileSize, offset, origin);
    if (!FnvOei::Seek(m_pFile, static_cast<std::int64_t>(m_uiFileIndex) + position, SEEK_SET))
        m_uiAbsoluteCurrentPos = m_uiFilePos = m_uiBufferSize = position;
    else
        m_bGood = false;
}
unsigned ArchiveFile::ReadRawData(void* out, unsigned bytes)
{
    if (!Open(false, false))
        return 0;
    const auto wanted = (std::min)(bytes, m_uiFileSize - m_uiBufferSize);
    if (!wanted)
        return 0;
    unsigned read;
    if (out)
        read = static_cast<unsigned>(FnvOei::Read(out, wanted, m_pFile));
    else
        read = !FnvOei::Seek(m_pFile, wanted, SEEK_CUR) ? wanted : 0;
    m_uiFilePos = (m_uiBufferSize += read);
    if (read != wanted)
        m_bGood = false;
    return read;
}

// 0x00afc430. Length is a little-endian uint32, followed by a zlib stream.
CompressedArchiveFile::CompressedArchiveFile(const char* name, Archive* archive, unsigned offset,
                                             unsigned size, int buffer)
    : ArchiveFile(name, archive, offset, size, buffer), inflater(nullptr)
{
    if (!m_bGood)
        return;
    m_bGood = false;
    unsigned char length[4];
    if (storedLength <= sizeof(length) || FnvOei::Read(length, sizeof(length), m_pFile) != sizeof(length))
        return;
    m_uiValueId = m_uiFileSize = unsigned(length[0]) | (unsigned(length[1]) << 8) |
                               (unsigned(length[2]) << 16) | (unsigned(length[3]) << 24);
    m_uiFileIndex += sizeof(length);
    storedLength -= sizeof(length);
    // The local unique owner also handles a vector allocation failure during construction.
    std::unique_ptr<FnvStartup::ArchiveInflater> state(new FnvStartup::ArchiveInflater);
    if (state->Initialize(m_pFile, m_uiFileIndex, storedLength, static_cast<unsigned>(buffer)) &&
        (m_uiFileSize || state->VerifyEnd(m_pFile, 0)))
    {
        inflater = state.release();
        m_bGood = true;
    }
}
CompressedArchiveFile::~CompressedArchiveFile() { delete inflater; }
void CompressedArchiveFile::SetEndianSwap(bool swap) { ArchiveFile::SetEndianSwap(swap); }
void CompressedArchiveFile::Seek(int offset, int origin)
{
    if (!Open(false, false))
        return;
    const auto position = FnvStartup::ClampArchiveSeek(m_uiBufferSize, m_uiFileSize, offset, origin);
    if (position < m_uiBufferSize)
    {
        if (!inflater->Restart(m_pFile, storedLength))
        {
            m_bGood = false;
            return;
        }
        m_uiBufferSize = 0;
    }
    ReadRawData(nullptr, position - m_uiBufferSize);
    m_uiAbsoluteCurrentPos = m_uiBufferSize;
}
unsigned CompressedArchiveFile::ReadRawData(void* out, unsigned bytes)
{
    if (!Open(false, false) || !inflater)
        return 0;
    const auto wanted = (std::min)(bytes, m_uiFileSize - m_uiBufferSize);
    if (!wanted)
        return 0;
    unsigned read = 0;
    const auto good = inflater->Read(m_pFile, out, wanted, m_uiFileSize, read);
    m_uiFilePos = (m_uiBufferSize += read);
    if (!good || (m_uiBufferSize == m_uiFileSize && !inflater->VerifyEnd(m_pFile, m_uiFileSize)))
    {
        m_bGood = false;
        return 0;
    }
    return read;
}

namespace {
ArchiveFile* OpenArchiveRecord(Archive& archive, unsigned sizeFlags, unsigned offsetFlags,
                               unsigned buffer, const char* name)
{
    const auto storedSize = sizeFlags & FnvStartup::StoredSizeMask;
    using FnvStartup::BsaDataOffsetMask;
    if (!storedSize || !(offsetFlags & BsaDataOffsetMask) ||
        ((offsetFlags & FnvStartup::BsaInvalidated) != 0) != archive.HasStatus(8))
        return nullptr;
    const auto offset = offsetFlags & BsaDataOffsetMask;
    const bool compressed = archive.HasArchiveFlag(FnvStartup::ArchiveCompressed) !=
                            ((sizeFlags & FnvStartup::CompressionOverride) != 0);
    std::unique_ptr<ArchiveFile> file(compressed
        ? new CompressedArchiveFile(name, &archive, offset, storedSize, static_cast<int>(buffer))
        : new ArchiveFile(name, &archive, offset, storedSize, static_cast<int>(buffer)));
    return file->IsGood() ? file.release() : nullptr;
}
}

// 0x00afa550. Snapshot the fixed-width disk fields under the archive lock;
// the stream itself retains the archive without using its shared cursor.
ArchiveFile* Archive::OpenFile(unsigned dir, unsigned index, unsigned buffer, const char* name)
{
    unsigned size, offset;
    {
        const FnvStartup::ArchiveGuard lock(*this);
        if (HasStatus(1) || !pDirectories || dir >= GetDirectoryCount())
            return nullptr;
        const auto& folder = pDirectories[dir];
        if (!folder.m_pFiles || index >= folder.m_uiCount)
            return nullptr;
        size = folder.m_pFiles[index].iSize;
        offset = folder.m_pFiles[index].iOffset;
    }
    return OpenArchiveRecord(*this, size, offset, buffer, name);
}

