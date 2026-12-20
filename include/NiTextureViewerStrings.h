#pragma once

// Shared by the texture property (A6BDD0) and texture effect (A93400).
// The caller hands each allocated line to the viewer array.
char* BuildTextureAddressModeString(const char* prefix, int mode);
char* BuildFilterModeString(const char* prefix, unsigned mode);
