#pragma once

// PC 00406d00: size is the capacity in bytes including space for the terminator.
int __cdecl BSsprintf(char* buffer, int size, const char* format, ...);
