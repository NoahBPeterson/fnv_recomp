#pragma once

// The native startup and texture transforms share these 512-entry tables.
extern float DAT_011f52e0[512]; // sine
extern float DAT_011f4ae0[512]; // cosine
void __cdecl InitTrigTables();
