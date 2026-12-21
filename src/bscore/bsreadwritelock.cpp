#include "../../include/BGSEntryPointPerkEntry.h"

// Runs the BGSPerkEntry constructor (0x005e9530), then sets the derived vtable and clears the function data, conditions, condition count and function.
// @fnv 0x005e9f60
// pdb: BGSEntryPointPerkEntry::BGSEntryPointPerkEntry | BGSPerk.obj | debug, upstream name already matches, high
BGSEntryPointPerkEntry::BGSEntryPointPerkEntry()
{
    m_pFunctionData = 0;
    m_pConditions = 0;
    Data.m_ucConditionCount = 0;
    Data.m_ucFunction = 0;
}

#include "../../include/BSReadWriteLock.h"
#include <intrin.h>

extern "C" __declspec(dllimport) unsigned long __stdcall GetCurrentThreadId();
extern "C" __declspec(dllimport) void __stdcall Sleep(unsigned long);

// @fnv 0x00aa62e0
void BSReadWriteLock::UnlockWrite()
{
    --m_uiLockState;
    if (m_uiLockState == 0x80000000u)
    {
        // PC publishes the unlocked state first, then clears the owner ID.
        const long current = static_cast<long>(m_uiLockState);
        _InterlockedCompareExchange(reinterpret_cast<volatile long*>(&m_uiLockState), 0, current);
        m_uiWriterThreadId = 0;
    }
}

// @fnv 0x00aa6060
void BSReadWriteLock::LockForWrite()
{
    const unsigned int thread = GetCurrentThreadId();
    if (m_uiWriterThreadId == thread)
    {
        ++m_uiLockState;
        return;
    }
    auto* state = reinterpret_cast<volatile long*>(&m_uiLockState);
    long readers = m_uiLockState & 0x0fffffff;
    long reserved = static_cast<long>(m_uiLockState | 0x80000000u);
    while (_InterlockedCompareExchange(state, reserved, readers) != readers)
    {
        Sleep(0);
        readers = m_uiLockState & 0x0fffffff;
        reserved = static_cast<long>(m_uiLockState | 0x80000000u);
    }
    // The reservation prevents new readers; wait for the previous ones to leave.
    constexpr long writer = static_cast<long>(0x80000000u);
    while (_InterlockedCompareExchange(state, writer + 1, writer) != writer)
        Sleep(0);
    m_uiWriterThreadId = thread;
}

// @fnv 0x00aa6120
bool BSReadWriteLock::TryLockForRead()
{
    if (m_uiWriterThreadId == GetCurrentThreadId())
    {
        ++m_uiLockState;
        return true;
    }
    auto* state = reinterpret_cast<volatile long*>(&m_uiLockState);
    long count = m_uiLockState & 0x0fffffff;
    while (_InterlockedCompareExchange(state, count + 1, count) != count)
    {
        if (m_uiLockState & 0x80000000u)
            return false;
        Sleep(0);
        count = m_uiLockState & 0x0fffffff;
    }
    return true;
}

// @fnv 0x00aa61b0
bool BSReadWriteLock::TryLockForWrite()
{
    const unsigned int thread = GetCurrentThreadId();
    if (m_uiWriterThreadId == thread)
    {
        ++m_uiLockState;
        return true;
    }
    auto* state = reinterpret_cast<volatile long*>(&m_uiLockState);
    if (_InterlockedCompareExchange(state, static_cast<long>(0x80000001u), 0) != 0)
        return false;
    m_uiWriterThreadId = thread;
    return true;
}

// @fnv 0x00aa6220
bool BSReadWriteLock::TryLockForWriteAndReserve()
{
    const unsigned int thread = GetCurrentThreadId();
    if (m_uiWriterThreadId == thread)
    {
        ++m_uiLockState;
        return true;
    }
    const long observed = static_cast<long>(m_uiLockState);
    if (m_uiWriterThreadId != 0)
        return false;
    auto* state = reinterpret_cast<volatile long*>(&m_uiLockState);
    constexpr long writer = static_cast<long>(0x80000000u);
    const long reserved = static_cast<long>(m_uiLockState | 0x80000000u);
    if (_InterlockedCompareExchange(state, reserved, observed) != observed)
        return false;
    // Unlike TryLockForWrite, a failed second CAS leaves the reservation set.
    if (_InterlockedCompareExchange(state, writer + 1, writer) != writer)
        return false;
    m_uiWriterThreadId = thread;
    return true;
}

// @fnv 0x00aa62c0
void BSReadWriteLock::UnlockRead()
{
    _InterlockedDecrement(reinterpret_cast<volatile long*>(&m_uiLockState));
}
