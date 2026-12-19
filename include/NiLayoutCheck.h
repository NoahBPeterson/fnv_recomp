#pragma once

// The original Win32 compiler needs the typedef form. These checks also run
// in the native build, where the old x86-only assertions would be stripped.
#if defined(_M_X64)
#define FNV_NI_LAYOUT_CHECK(name, actual, x86, x64) static_assert((actual) == (x64), #actual)
#else
#define FNV_NI_LAYOUT_CHECK(name, actual, x86, x64) typedef char name[((actual) == (x86)) ? 1 : -1]
#endif
