// 00995830 -> 00995870/00995890. The manager's cover map owns the
// recursive write count and writer ID; neither belongs to a world space.
#include <intrin.h>
extern "C" __declspec(dllimport) unsigned long __stdcall GetCurrentThreadId();

void ReleaseOwnedCoverWrites()
{
    auto* cover = g_011f1958 ? g_011f1958->pCoverMap : nullptr;
    if (!cover)
        return;
    auto& lock = cover->Lock;
    constexpr unsigned writer = 0x80000000u;
    if (lock.m_uiWriterThreadId != GetCurrentThreadId() || lock.m_uiLockState <= writer)
        return;
    // No reader or other writer can enter while the write bit is set.
    // Clear ownership before publishing the unlocked state.
    lock.m_uiWriterThreadId = 0;
    _InterlockedExchange(reinterpret_cast<volatile long*>(&lock.m_uiLockState), 0);
}
