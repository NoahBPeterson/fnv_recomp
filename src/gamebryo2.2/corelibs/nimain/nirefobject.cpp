#include "fnv_x64.h"
#include "fnv_native_nirefobject.inl"
#include "nirefobject_queue.h"

// @fnv 0x009054a0
// BSTCommonMessageQueue<ActorPathingMessage>::Push shares this compilation unit.
// PC 0x0043b460 takes (address, expected, desired), the reverse of the
// intrinsic's last two arguments. Both 0x0040fbe0 calls are empty on PC.
bool ScrapHeapTaskQueue::QueueCall(void* message)
{
    while (_InterlockedCompareExchange(&lock, 1, 0) != 0)
    {
    }
    struct Release
    {
        volatile long& word;
        ~Release() { _InterlockedCompareExchange(&word, 0, 1); }
    } release{lock};

    return Enqueue(message);
}
