#pragma once

// Main owns both queues, even when the single-threaded path leaves them idle.
// Keep the data layout independent of the matching units' local #pragma pack.
#pragma pack(push, 8)
#include "BSPackedTask.h"
#include "CountingSemaphore.h"

namespace FnvTasks {
static_assert(sizeof(BSPackedTask) == 8 * sizeof(void*), "one pointer per task lane");

// Select the same union member the task decoder reads. Do not pack adjacent
// ints or floats into the high half of a pointer-sized slot on Win64.
inline void Store(BSPackedTask__PackedTaskVariantData& slot, void* value) { slot.pData = value; }
inline void Store(BSPackedTask__PackedTaskVariantData& slot, int value) { slot.iData = value; }
inline void Store(BSPackedTask__PackedTaskVariantData& slot, unsigned value) { slot.iData = static_cast<int>(value); }
inline void Store(BSPackedTask__PackedTaskVariantData& slot, float value) { slot.fData = value; }
inline void Store(BSPackedTask__PackedTaskVariantData& slot, bool value) { slot.bData = value; }

template<class... Args>
BSPackedTask Make(int opcode, Args... args) {
    static_assert(sizeof...(args) <= 7, "too many packed task arguments");
    BSPackedTask task{};
    auto& slots = task.m_akPackedTaskVariantData;
    slots[0].iData = opcode;
    unsigned index = 1;
    int writes[] = {0, (Store(slots[index++], args), 0)...};
    (void)writes;
    return task;
}

class Queue {
public:
    using Callback = void (*)(const BSPackedTask&);
    struct Node;
    struct Page;
    struct Storage {
        Page* pages = nullptr;
        Node* recycled = nullptr;
        Node* next = nullptr;
        Node* limit = nullptr;
        Storage() = default;
        Storage(const Storage&) = delete;
        Storage& operator=(const Storage&) = delete;
        ~Storage();
    };
    Queue(Storage& storage, Callback callback);
    virtual ~Queue() = default;
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void BeginInput() { inputs.Signal(); }
    void EndInput() { inputs.Wait(); }
    bool Push(const BSPackedTask& task);
    void Process();
    bool HasPendingWork();

private:
    struct Lock;
    volatile long lock = 0;
    Storage& pool;
    Node* head = nullptr;
    Node** tail = &head;
    CountingSemaphore inputs;
    Callback dispatch;
    bool processing = false;
};

class MainQueues {
public:
    MainQueues();
    ~MainQueues();
    void Start();
    void Stop();
private:
    Queue::Storage primaryPool;
    Queue primary;
    Queue::Storage secondaryPool;
    Queue secondary;
};
static_assert(sizeof(Queue) == (sizeof(void*) == 4 ? 40 : 80), "packed queue");
static_assert(sizeof(MainQueues) == (sizeof(void*) == 4 ? 112 : 224), "Main task storage");

void BeginInput();
void EndInput();
void BeginSecondaryInput();
void EndSecondaryInput();
void ProcessPrimary();
void ProcessSecondary();
bool ShouldQueueMore();
unsigned long ProcessingThread();
void SetActive(bool active);
}
#pragma pack(pop)
