
#include "nibinaryloadsave_decls.h"

// @fnv 0x00a29580
void NiTrackStream::ReadBool(NiStream& stream, TrackBoolKey& key)
{
    ReadTime(stream, key.time);
    unsigned char value = 0;
    Read(stream, value);
    key.value = value != 0;
}
