#pragma once
#include <stdlib.h>

// The PC's 00401080 / 00407a90 wrappers call the CRT byte reversals
// 00ec3bad / 00ec3bda. The extra empty by-value endian tag is unused.
void __cdecl BSEndian_00401080(int* value);
void __cdecl BSEndian_00407a90(short* value);
