#pragma once

template <class T> class NiTPrimitiveArray;
typedef NiTPrimitiveArray<const char*> NiViewerStringsArray;

// Takes ownership of the formatted line, including on a failed grow.
void AppendViewerString(NiViewerStringsArray& strings, const char* text);

// The caller owns each non-null result and releases it with _NiFree_00aa10f0.
// Keep the existing PC entry names; different BS modules use different subsets.
char* NiViewerStrings_NiGetViewerString_Title(const char* name);
char* NiGetViewerString(const char* name, bool value);
void* FormatStringAssignment(const char* name, char value);
char* NiGetViewerString_00a7d410(const char* name, unsigned char value);
char* NiGetViewerString_00a7d450(const char* name, short value);
char* NiGetViewerString_00a7d490(const char* name, unsigned short value);
char* NiGetViewerString_00a7d4d0(const char* name, int value);
char* NiGetViewerString_00a7d510(const char* name, unsigned value);
char* NiGetViewerString_00a7d550(const char* name, float value);
char* NiGetViewerString_00a7d5a0(const char* name, void* value);
char* NiGetViewerString_00a7d5e0(const char* name, const char* value);
