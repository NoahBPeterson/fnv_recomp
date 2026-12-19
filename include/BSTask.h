#pragma once

#include <stddef.h>

enum BS_TASK_STATE
{
    BS_TASK_STATE_PENDING = 0,
    BS_TASK_STATE_QUEUED = 1,
    BS_TASK_STATE_MOVING = 2,
    BS_TASK_STATE_RUNNING = 3,
    BS_TASK_STATE_FINISHED = 4,
    BS_TASK_STATE_COMPLETED = 5,
    BS_TASK_STATE_CANCELED = 6
};

#pragma pack(push, 4)
template <class T>
class BSTask
{
public:
    union
    {
        unsigned char taskStorage[0x14];
        struct
        {
            unsigned int unk04;
            volatile int BackgroundTask;
            BS_TASK_STATE eState;
            T Key;
        };
    };

    BSTask();
    virtual ~BSTask();
    virtual void Run();
    virtual void Finish();
    virtual void Cancel(BS_TASK_STATE state, void* parent);
    virtual bool GetDescription(char* description, unsigned int bufferSize);
    void Cancel();
};
#pragma pack(pop)

// Four-byte packing keeps the 20-byte task payload directly after the vptr.
#if defined(_M_X64)
#define FNV_BSTASK_LAYOUT_CHECK(name, condition) static_assert((condition), #condition)
#else
#define FNV_BSTASK_LAYOUT_CHECK(name, condition) typedef char name[(condition) ? 1 : -1]
#endif
FNV_BSTASK_LAYOUT_CHECK(BSTask_size, sizeof(BSTask<__int64>) == sizeof(void*) + 20);
FNV_BSTASK_LAYOUT_CHECK(BSTask_storage_offset, offsetof(BSTask<__int64>, taskStorage) == sizeof(void*));
FNV_BSTASK_LAYOUT_CHECK(BSTask_refcount_offset, offsetof(BSTask<__int64>, BackgroundTask) == sizeof(void*) + 4);
FNV_BSTASK_LAYOUT_CHECK(BSTask_state_offset, offsetof(BSTask<__int64>, eState) == sizeof(void*) + 8);
FNV_BSTASK_LAYOUT_CHECK(BSTask_key_offset, offsetof(BSTask<__int64>, Key) == sizeof(void*) + 12);
#undef FNV_BSTASK_LAYOUT_CHECK
