#include "bsspinlock.h"
#include <Windows.h>

// @fnv 0x0040fbf0
void RecursiveSpinLock::Lock(const char*)
{
    const unsigned int thread = GetCurrentThreadId();
    if (m_uiOwningThreadID == thread)
    {
        ++m_uiRecursionCount;
        return;
    }

    unsigned int attempts = 0;
    while (InterlockedCompareExchange(reinterpret_cast<volatile long*>(&m_uiOwningThreadID),
                                      static_cast<long>(thread), 0) != 0)
        Sleep(++attempts > 10000 ? 1 : 0);
    m_uiRecursionCount = 1;
}

// @fnv 0x0078d200
bool RecursiveSpinLock::TryLock()
{
    const unsigned int thread = GetCurrentThreadId();
    if (m_uiOwningThreadID == thread)
    {
        ++m_uiRecursionCount;
        return true;
    }
    if (InterlockedCompareExchange(reinterpret_cast<volatile long*>(&m_uiOwningThreadID),
                                   static_cast<long>(thread), 0) != 0)
        return false;
    m_uiRecursionCount = 1;
    return true;
}
