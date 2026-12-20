#pragma once

// Both PC streaming callers pass three arguments. The Windows default
// at AA29E0 ignores the last one and returns zero.
using NiMessageCallback = int (__cdecl*)(const char*, const char*, int);
extern NiMessageCallback g_NiMessageBox;
int __cdecl NiMessageBoxUtilities_DefaultMessageBox(const char* text, const char* title);
