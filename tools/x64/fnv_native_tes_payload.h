#pragma once

#include "fnv_tes_metadata.h"
#include "zlib.h"

namespace FnvTES {
inline bool InflateRecord(unsigned char* input, unsigned stored, unsigned char* output, unsigned length)
{
    if (stored < 6 || !length)
        return false;
    z_stream stream{};
    if (inflateInit(&stream) != Z_OK)
        return false;
    stream.next_in = input;
    stream.avail_in = stored;
    stream.next_out = output;
    stream.avail_out = length;
    const int status = inflate(&stream, Z_FINISH);
    // The game's zlib fork skips its own trailer validation.
    const auto expected = ReadInteger(input + stored - 4, 4, true);
    const bool valid = status == Z_STREAM_END && stream.total_out == length &&
        stream.total_in == stored && adler32(1, output, length) == expected;
    inflateEnd(&stream);
    return valid;
}
}
