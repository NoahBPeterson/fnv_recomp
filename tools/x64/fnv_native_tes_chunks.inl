// Read-only TES record subrecords. A subrecord's header is always six bytes;
// XXXX supplies a 32-bit size for the *next* subrecord, not a new payload.
#include "fnv_native_allocator.h"
#include "MEM_CONTEXT.h"
#include "AutoMemContext.h"
#include "fnv_native_tes_payload.h"

namespace {

bool ReadFormBytes(TESFile& file, unsigned offset, void* data, unsigned length)
{
    const bool compressed = file.IsCurrentFormCompressed();
    const unsigned size = compressed ? file.GetDecompressedBufferSize() : file.m_currentform.length;
    if (offset > size || length > size - offset)
        return false;
    if (!length)
        return true;
    if (compressed)
    {
        const auto* plain = file.pDecompressedFormBuffer;
        if (!plain)
            return false;
        memcpy(data, plain + offset, length);
        return true;
    }
    const auto position = std::uint64_t(file.m_fileoffset) + FnvTES::RecordBytes + offset;
    return file.m_pFile && position <= file.m_filesize && length <= file.m_filesize - position &&
        FnvTES::Seek(*file.m_pFile, static_cast<unsigned>(position)) &&
        file.m_pFile->ReadRawData(data, length) == length;
}

template<class T>
bool ReadTESScalar(TESFile& file, T* out)
{
    static_assert(sizeof(T) == 2 || sizeof(T) == 4, "TES scalar is a two or four byte field");
    if (!out || file.GetChunkSize() != sizeof(T))
        return false;
    unsigned char raw[sizeof(T)];
    if (!file.GetChunkData(raw, sizeof raw))
        return false;
    if (file.IsEndianConversionRequired())
        for (unsigned i = 0; i < sizeof raw / 2; ++i)
        {
            const auto a = raw[i];
            raw[i] = raw[sizeof raw - i - 1];
            raw[sizeof raw - i - 1] = a;
        }
    memcpy(out, raw, sizeof raw);
    return true;
}
}

// 0x004740a0. Initialize the actual native z_stream; don't reuse the retail
// x86 state size or the 56-byte z_stream size passed to inflateInit.
void TESFile::DecompressCurrentForm()
{
    if (!m_pFile || pDecompressedFormBuffer || !IsCurrentFormCompressed() ||
        m_currentform.length < 10 || !FindFormEnumIndex(m_currentform.form))
        return;
    AutoMemContext context(MEM_CONTEXT_MEM_CONTEXT_TES_FORMS);
    const auto start = std::uint64_t(m_fileoffset) + FnvTES::RecordBytes;
    if (start > m_filesize || m_currentform.length > m_filesize - start ||
        !FnvTES::Seek(*m_pFile, static_cast<unsigned>(start)))
        return;
    unsigned char lengthBytes[4];
    if (m_pFile->ReadRawData(lengthBytes, sizeof lengthBytes) != sizeof lengthBytes)
        return;
    const auto length = static_cast<unsigned>(FnvTES::ReadInteger(lengthBytes, 4, bMustEndianConvert));
    // Deflate can expand at most ~1032x; reject impossible advertised sizes
    // before allocating, without choosing an engine-specific record limit.
    const unsigned stored = m_currentform.length - sizeof lengthBytes;
    if (!length || length > std::uint64_t(stored) * 1032)
        return;
    std::vector<unsigned char> compressed(stored);
    if (m_pFile->ReadRawData(compressed.data(), stored) != stored)
        return;
    auto* plain = static_cast<unsigned char*>(FnvMemory::Allocate(length));
    if (!plain)
        return;
    if (!FnvTES::InflateRecord(compressed.data(), stored, plain, length))
    {
        FnvMemory::Free(plain);
        return;
    }
    pDecompressedFormBuffer = reinterpret_cast<char*>(plain);
    iDecompressedFormBufferSize = length;
}

unsigned TESFile::GetDecompressedBufferSize() { return iDecompressedFormBufferSize; }

// 0x00472d30. Use the size of the current uncompressed/decompressed payload,
// regardless of where the process allocator placed the output buffer.
bool TESFile::ReadChunkHeader()
{
    ClearCurrentChunk();
    m_chunkoffset = 0;
    if (FnvTES::IsContainer(m_currentform.form))
        return false;
    if (IsCurrentFormCompressed() && !GetDecompressedBuffer())
        return false;
    unsigned char bytes[FnvTES::ChunkBytes];
    if (!ReadFormBytes(*this, m_formoffset, bytes, sizeof bytes))
        return false;
    unsigned tag = static_cast<unsigned>(FnvTES::ReadInteger(bytes, 4, bMustEndianConvert));
    unsigned size = static_cast<unsigned>(FnvTES::ReadInteger(bytes + 4, 2, bMustEndianConvert));
    if (tag == FnvTES::XXXX)
    {
        unsigned char extended[4 + FnvTES::ChunkBytes];
        if (size != 4 || !ReadFormBytes(*this, m_formoffset + FnvTES::ChunkBytes, extended, sizeof extended))
            return false;
        size = static_cast<unsigned>(FnvTES::ReadInteger(extended, 4, bMustEndianConvert));
        tag = static_cast<unsigned>(FnvTES::ReadInteger(extended + 4, 4, bMustEndianConvert));
        m_formoffset += FnvTES::ChunkBytes + 4;
    }
    const unsigned formSize = IsCurrentFormCompressed() ? iDecompressedFormBufferSize : m_currentform.length;
    if (!tag || size > formSize - m_formoffset - FnvTES::ChunkBytes)
        return false;
    m_currentchunkID = static_cast<CHUNK_ID>(tag);
    m_actualChunkSize = size;
    return true;
}

unsigned TESFile::GetChunkID()
{
    if (!m_currentchunkID)
        ReadChunkHeader();
    return static_cast<unsigned>(m_currentchunkID);
}

unsigned TESFile::GetChunkSize() { return m_actualChunkSize; }
bool TESFile::GetChunkData() { return IsEndianConversionRequired(); } // Folded 0x00401680.

bool TESFile::NextChunk()
{
    if (!GetChunkID())
        return false;
    m_formoffset += FnvTES::ChunkBytes + m_actualChunkSize;
    return ReadChunkHeader();
}

bool TESFile::GetNextChunk() { return NextChunk(); }

bool TESFile::SetOffsetChunk(unsigned offset)
{
    const auto payload = std::uint64_t(m_fileoffset) + FnvTES::RecordBytes;
    if (IsCurrentFormCompressed() || offset < payload || offset - payload >= m_currentform.length)
        return false;
    m_formoffset = static_cast<unsigned>(offset - payload);
    return ReadChunkHeader();
}

bool TESFile::GetChunkData(void* data, unsigned limit)
{
    if (!GetChunkID())
        return false;
    m_chunkoffset = 0;
    if (!m_actualChunkSize)
        return true;
    if (!data)
        return false;
    unsigned count = m_actualChunkSize;
    if (limit && limit < count)
    {
        count = limit - 1;
        static_cast<char*>(data)[count] = 0;
    }
    if (!ReadFormBytes(*this, m_formoffset + FnvTES::ChunkBytes, data, count))
        return false;
    m_chunkoffset = count;
    return true;
}

bool TESFile::GetChunkData(unsigned short* data) { return ReadTESScalar(*this, data); }
bool TESFile::GetChunkData(short* data) { return ReadTESScalar(*this, data); }
bool TESFile::GetChunkData(unsigned int* data) { return ReadTESScalar(*this, data); }
bool TESFile::GetChunkData(int* data) { return ReadTESScalar(*this, data); }
bool TESFile::GetChunkData(float* data) { return ReadTESScalar(*this, data); }
