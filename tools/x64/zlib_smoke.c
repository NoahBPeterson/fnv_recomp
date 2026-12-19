#include <stdio.h>
#include <string.h>
#include "zlib.h"

/* Exercise the patched inflate and original deflate from the actual manifest.
   No game files are required. */
int main(void)
{
    unsigned char expected[4096];
    unsigned char compressed[4608];
    unsigned char decoded[sizeof(expected) + 1];
    unsigned long compressed_size = sizeof(compressed);
    z_stream stream = {0};
    size_t i;
    int status;

    for (i = 0; i < sizeof(expected); ++i)
        expected[i] = (unsigned char)(i ^ (i >> 8));
    if (compress(compressed, &compressed_size, expected, sizeof(expected)) != Z_OK)
        return 1;
    if (inflateInit(&stream) != Z_OK)
        return 2;
    stream.next_in = compressed;
    stream.avail_in = (unsigned int)compressed_size;
    stream.next_out = decoded;
    stream.avail_out = sizeof(decoded);
    status = inflate(&stream, Z_FINISH);
    if (status != Z_STREAM_END || stream.total_out != sizeof(expected)
            || memcmp(decoded, expected, sizeof(expected)) != 0) {
        inflateEnd(&stream);
        return 3;
    }
    if (inflateEnd(&stream) != Z_OK)
        return 4;
    printf("Native zlib round-trip passed: %zu bytes\n", sizeof(expected));
    return 0;
}
