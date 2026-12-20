// Reconstructed bCore spin-lock (bscore/bsspinlock.h).
//
// object to 0x20). The remaining API (out-of-line Lock/TryLock/Unlock
// and the two static tunables) is declared from the cross-referenced
// original code: 0x0040fbf0 Lock(name), 0x0078d200 TryLock,
// 0x0040fba0 Unlock.
#ifndef BSCORE_BSSPINLOCK_H
#define BSCORE_BSSPINLOCK_H

#include <stddef.h>
#include "../../include/NiLayoutCheck.h"
#include "../../include/RecursiveSpinLock.h"

FNV_NI_LAYOUT_CHECK(SpinLock_size, sizeof(RecursiveSpinLock), 32, 32);
FNV_NI_LAYOUT_CHECK(SpinLock_alignment, __alignof(RecursiveSpinLock), 32, 32);
FNV_NI_LAYOUT_CHECK(SpinLock_owner, offsetof(RecursiveSpinLock, m_uiOwningThreadID), 0, 0);
FNV_NI_LAYOUT_CHECK(SpinLock_depth, offsetof(RecursiveSpinLock, m_uiRecursionCount), 4, 4);

// The process-wide bCore spin-lock.
RecursiveSpinLock g_spinLock;

// @fnv 0x0078d1f0
bool BSSpinLockGlobalTryLock()
{
    return g_spinLock.TryLock();
}

#endif
