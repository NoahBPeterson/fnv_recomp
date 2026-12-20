#pragma once

#include "NiBinaryStream.h"
#include "NiStream.h"
#include "NiTrackCallbacks.h"
#include "NiTrackRecords.h"

// The PC key streams call the current transfer function separately for each
// scalar. The stream may change while transferring a key. Advance by the
// actual count; these handlers do not stop the loop on a short transfer.
namespace NiTrackStream
{
    template<class T>
    void Read(NiStream& stream, T& value)
    {
        static_assert(sizeof(T) == 4 || sizeof(T) == 2 || sizeof(T) == 1, "key stream scalar");
        unsigned width = sizeof(T);
        auto* input = stream.m_pkIstr;
        const unsigned bytes = input->m_pfnRead(input, &value, width, &width, 1);
        input->m_uiAbsoluteCurrentPos += bytes;
    }

    template<class T>
    void Write(NiStream& stream, const T& value)
    {
        static_assert(sizeof(T) == 4 || sizeof(T) == 2 || sizeof(T) == 1, "key stream scalar");
        unsigned width = sizeof(T);
        auto* output = stream.m_pkOstr;
        const unsigned bytes = output->m_pfnWrite(output, &value, width, &width, 1);
        output->m_uiAbsoluteCurrentPos += bytes;
    }

    void ReadTime(NiStream&, float&);
    void WriteTime(NiStream&, const float&);
    void ReadPosition(NiStream&, float&, float& x, float& y, float& z);
    void WritePosition(NiStream&, const float&, const float& x, const float& y, const float& z);
    void ReadTCBPosition(NiStream&, TCBPositionKey&);
    void WriteTCBPosition(NiStream&, const TCBPositionKey&);
    void ReadFour(NiStream&, float&, float (&value)[4]);
    void WriteRotation(NiStream&, const float&, float (&rotation)[4]);
    void ReadTCBRotation(NiStream&, TCBRotationKey&);
    void WriteTCBRotation(NiStream&, TCBRotationKey&);
    void WriteColor(NiStream&, const TrackColorKey&);
    void ReadBool(NiStream&, TrackBoolKey&);
    void WriteBool(NiStream&, const TrackBoolKey&);

    template<class Key, class Reader>
    void* Load(NiStream& stream, unsigned count, void* (__cdecl* allocate)(unsigned), Reader read)
    {
        auto* keys = static_cast<Key*>(allocate(count));
        if (!keys)
            return nullptr;
        try {
            for (unsigned i = 0; i < count; ++i)
                read(stream, keys[i]);
        } catch (...) {
            NiStepPosKey_DeleteArray(keys);
            throw;
        }
        return keys;
    }
}
