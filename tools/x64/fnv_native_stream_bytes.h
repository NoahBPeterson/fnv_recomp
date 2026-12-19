#pragma once

#include "NiBinaryStream.h"
#include "NiStream.h"
#include <stdexcept>

namespace FnvStartup {

inline void ReadStreamBytes(NiStream& stream, void* bytes, unsigned count, unsigned componentSize)
{
    if (!count)
        return;
    auto* input = stream.m_pkIstr;
    if (!input || !input->m_pfnRead)
        throw std::runtime_error("No input stream for Gamebryo object");
    const unsigned read = input->m_pfnRead(input, bytes, count, &componentSize, 1);
    input->m_uiAbsoluteCurrentPos += read;
    if (read != count)
        throw std::runtime_error("Truncated Gamebryo object");
}

inline void WriteStreamBytes(NiStream& stream, const void* bytes, unsigned count, unsigned componentSize)
{
    if (!count)
        return;
    auto* output = stream.m_pkOstr;
    if (!output || !output->m_pfnWrite)
        throw std::runtime_error("No output stream for Gamebryo object");
    const unsigned written = output->m_pfnWrite(output, bytes, count, &componentSize, 1);
    output->m_uiAbsoluteCurrentPos += written;
    if (written != count)
        throw std::runtime_error("Could not write Gamebryo object");
}

template <class T> void ReadStreamValue(NiStream& stream, T& value)
{
    ReadStreamBytes(stream, &value, sizeof(T), sizeof(T));
}

template <class T> void WriteStreamValue(NiStream& stream, const T& value)
{
    WriteStreamBytes(stream, &value, sizeof(T), sizeof(T));
}

}
