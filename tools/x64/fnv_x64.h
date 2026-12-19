#pragma once

#if !defined(_M_X64) && !defined(_M_IX86)
#error The native build requires a Microsoft x86 or x64 target.
#endif

#include <stddef.h>
#include <stdint.h>

static_assert(sizeof(long) == 4, "Windows long is 32 bits on both targets");

#ifdef __cplusplus
// Declare just the intrinsics used by the overlay. The full intrinsic header
// clashes with some units' private SSE declarations from the x86 build.
extern "C" unsigned __int64 __rdtsc();
extern "C" void __cpuid(int[4], int);
extern "C" void __debugbreak();
extern "C" long _InterlockedIncrement(long volatile*);
extern "C" long _InterlockedDecrement(long volatile*);
extern "C" long _InterlockedCompareExchange(long volatile*, long, long);
#pragma intrinsic(__rdtsc, __cpuid, __debugbreak)
#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement, _InterlockedCompareExchange)

#if defined(_M_X64)
static_assert(sizeof(void*) == 8, "x64 requires 64-bit pointers");
extern "C" unsigned __int64 __readgsqword(unsigned long);
#pragma intrinsic(__readgsqword)
inline uintptr_t FnvThreadLocalStorage() { return __readgsqword(0x58); }
#else
static_assert(sizeof(void*) == 4, "Win32 requires 32-bit pointers");
extern "C" unsigned long __readfsdword(unsigned long);
extern "C" long _InterlockedExchangeAdd(long volatile*, long);
#pragma intrinsic(__readfsdword, _InterlockedExchangeAdd)
inline uintptr_t FnvThreadLocalStorage() { return __readfsdword(0x2c); }

// Some reconstructed callers take the API address. Keep stdcall on Win32,
// where the intrinsic itself cannot be used as a function pointer.
inline long __stdcall FnvWin32InterlockedIncrement(volatile long* p) { return _InterlockedIncrement(p); }
inline long __stdcall FnvWin32InterlockedDecrement(volatile long* p) { return _InterlockedDecrement(p); }
inline long __stdcall FnvWin32InterlockedCompareExchange(volatile long* p, long value, long expected)
{
    return _InterlockedCompareExchange(p, value, expected);
}
inline long __stdcall FnvWin32InterlockedExchangeAdd(volatile long* p, long value)
{
    return _InterlockedExchangeAdd(p, value);
}
#endif
#endif
