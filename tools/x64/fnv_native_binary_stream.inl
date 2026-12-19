// NiBinaryStream's common native implementation. Leaf streams install their
// own transfer and seek callbacks; the abstract base only tracks position.
#include "NiBinaryStream.h"
#include "NiFile.h"

NiBinaryStream::NiBinaryStream()
    : m_uiAbsoluteCurrentPos(0), m_pfnRead(nullptr), m_pfnWrite(nullptr) {}
NiBinaryStream::~NiBinaryStream() = default;
unsigned NiBinaryStream::GetPosition() { return m_uiAbsoluteCurrentPos; }
unsigned NiBinaryStream::GetPosition() const { return m_uiAbsoluteCurrentPos; }
NiBinaryStream::operator bool() { return m_pfnRead || m_pfnWrite; }
NiBinaryStream::operator bool() const { return const_cast<NiBinaryStream*>(this)->operator bool(); }
bool NiBinaryStream::FileIsGood() { return operator bool(); }
void NiBinaryStream::Seek(int) {} // The base has no backing storage.
void NiBinaryStream::SetEndianSwap(bool) {} // Endianness is set by the concrete stream.
void NiBinaryStream::Seek(int offset, int origin)
{
    if (auto* file = dynamic_cast<NiFile*>(this))
        file->Seek(offset, origin);
    else if (origin == SEEK_CUR)
        Seek(offset);
}
unsigned NiBinaryStream::GetFileSize() const
{
    const auto* file = dynamic_cast<const NiFile*>(this);
    return file ? const_cast<NiFile*>(file)->GetFileSize() : 0;
}
unsigned NiBinaryStream::BinaryRead(void* data, unsigned bytes, unsigned* sizes, unsigned count)
{
    const auto read = m_pfnRead && bytes ? m_pfnRead(this, data, bytes, sizes, count) : 0;
    m_uiAbsoluteCurrentPos += read;
    return read;
}
unsigned NiBinaryStream::BinaryRead(void* data, unsigned bytes, int* sizes, unsigned count)
{
    return BinaryRead(data, bytes, reinterpret_cast<unsigned*>(sizes), count);
}
unsigned NiBinaryStream::BinaryRead(void* data, unsigned bytes)
{
    unsigned element = 1;
    return BinaryRead(data, bytes, &element, 1);
}
unsigned NiBinaryStream::BinaryWrite(const void* data, unsigned bytes, unsigned* sizes, unsigned count)
{
    const auto written = m_pfnWrite && bytes ? m_pfnWrite(this, data, bytes, sizes, count) : 0;
    m_uiAbsoluteCurrentPos += written;
    return written;
}
void NiBinaryStream::BinaryWrite(const void* data, unsigned bytes, unsigned element)
{
    BinaryWrite(data, bytes, &element, 1);
}
unsigned NiBinaryStream::ReadIntoBuffer(void* data, unsigned bytes) { return BinaryRead(data, bytes); }
unsigned NiBinaryStream::WriteFromBuffer(const void* data, unsigned bytes)
{
    unsigned element = 1;
    return BinaryWrite(data, bytes, &element, 1);
}
unsigned NiBinaryStream::Read(void* data, unsigned bytes) { return BinaryRead(data, bytes); }
unsigned NiBinaryStream::Read(void* data, unsigned bytes, unsigned* sizes, unsigned count)
{
    return BinaryRead(data, bytes, sizes, count);
}
unsigned NiBinaryStream::Write(const void* data, unsigned bytes) { return WriteFromBuffer(data, bytes); }
