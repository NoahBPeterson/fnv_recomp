#pragma once
#include <stddef.h>

// PC 00aa5fc0..00aa6330. Bit 31 reserves the lock for a writer.
// The low count holds active readers or the owner's recursive depth.
class BSReadWriteLock
{
public:
    BSReadWriteLock();
    void LockForRead();
    void LockForWrite();
    bool TryLockForRead();
    bool TryLockForWrite();
    bool TryLockForWriteAndReserve();
    void UnlockRead();
    void UnlockWrite();
    bool IsWritingThread() const;

    volatile unsigned int m_uiLockState;
    volatile unsigned int m_uiWriterThreadId;
};

static_assert(sizeof(void*) != 4 || sizeof(BSReadWriteLock) == 8, "PC BSReadWriteLock storage");
static_assert(sizeof(void*) != 4 || offsetof(BSReadWriteLock, m_uiWriterThreadId) == 4, "PC BSReadWriteLock owner");
