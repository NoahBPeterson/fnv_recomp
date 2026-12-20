#pragma once

struct TemporaryArena;
// PC 00c80130 writes both pointers, starting at BSTaskThread +0x24.
struct ArenaOwner
{
    TemporaryArena* arena;
    char* buffer;
};
void EnsureArenaAllocated(ArenaOwner* taskThread);
