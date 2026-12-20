#pragma once

#include "NiD3DXTexture.h"
#include <cstring>

namespace NiD3DX
{
    // Signed display settings captured once by renderer startup (PC 004DAF89).
    // The DDS reader treats their bit patterns as unsigned counts.
    extern int activeMipSkip;     // 0126EFC4
    extern int activeMipMinimum;  // 0126EFC8

    // PC E68C65..E68DBD. Only a 2D DDS with DXT1..5 storage gets this
    // adjustment. Keep the reported source dimensions and D3DX input size.
    inline bool SelectTextureMips(unsigned char* bytes, unsigned size, const ImageInfo& info,
                                  unsigned skip, unsigned minimum)
    {
        if (info.ResourceType != 3 || info.ImageFileFormat != 4)
            return true;
        constexpr unsigned headerSize = 0x80;
        if (size < headerSize)
            return false;
        unsigned header[headerSize / sizeof(unsigned)];
        std::memcpy(header, bytes, headerSize);
        const unsigned fourCC = header[0x54 / 4];
        if (!(header[0x50 / 4] & 4) || (fourCC & 0x00ffffffu) != 0x545844u ||
            fourCC < 0x31545844u || fourCC > 0x35545844u)
            return true;
        const unsigned blockBytes = fourCC == 0x31545844u ? 8 : 16;
        const unsigned levels = header[0x1c / 4];
        unsigned target = levels > skip ? levels - skip : 0;
        if (target < minimum)
            target = minimum;
        if (target >= levels)
            return true;
        unsigned width = info.Width, height = info.Height, offset = headerSize;
        for (unsigned i = levels; i > target; --i)
        {
            const unsigned w = width >= 4 ? width >> 2 : 1;
            const unsigned h = height >= 4 ? height >> 2 : 1;
            if (w > (size - offset) / blockBytes / h)
                return false;
            offset += w * h * blockBytes;
            width = width > 1 ? width >> 1 : 1;
            height = height > 1 ? height >> 1 : 1;
        }

        // The PC passes the original length after shortening the payload.
        // Compact in the retained original allocation, never expose a shorter
        // allocation at that length. No caller retains the unmodified bytes.
        header[0x10 / 4] = width;
        header[0x0c / 4] = height;
        header[0x1c / 4] = target;
        header[0x14 / 4] = width * height;
        std::memcpy(bytes, header, headerSize);
        std::memmove(bytes + headerSize, bytes + offset, size - offset);
        std::memset(bytes + headerSize + (size - offset), 0, offset - headerSize);
        return true;
    }
}
