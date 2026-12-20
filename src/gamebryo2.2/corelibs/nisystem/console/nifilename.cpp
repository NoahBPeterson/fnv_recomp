#include "nifilename_packet.h"
#include "../../../../../include/NiFilename.inl"

#pragma optimize("", off)
// Copies path into the buffer at offset 0x144, appends DAT_010a47b0, zeroes the fields at offsets 0 and 0x248, and returns the latter.
// @fnv 0x00b006b0
// pdb: BSSystemDir::DoOpen | BSSystemDir_Xenon.obj | debug, object-file run extension, low
// pdb params: apcPath
int FileNameComponents::SetFullPath(const char* path)
{
    if (!path)
        return 2;
    strcpy_s(reinterpret_cast<char*>(this) + 0x144, 260, path);
    strcat_s(reinterpret_cast<char*>(this) + 0x144, 260, "\\*");
    *reinterpret_cast<unsigned int*>(this) = 0;
    *reinterpret_cast<unsigned int*>(reinterpret_cast<char*>(this) + 0x248) = 0;
    return *reinterpret_cast<unsigned int*>(reinterpret_cast<char*>(this) + 0x248);
}
