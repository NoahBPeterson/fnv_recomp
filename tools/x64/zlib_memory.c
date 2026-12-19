#include <string.h>

/* The recipe renames these calls to record their original x86 targets.
   On AMD64, zlib needs their normal C semantics and size_t width. */
void* fnv_zlib_memcpy(void* destination, const void* source, size_t bytes)
{
    return memcpy(destination, source, bytes);
}

void* fnv_zlib_memset(void* destination, int value, size_t bytes)
{
    return memset(destination, value, bytes);
}
