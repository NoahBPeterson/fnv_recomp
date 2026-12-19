// Shared Windows implementation of the PC tasklet pool, 00b01d50..00b02970.
// One condition variable replaces the launch thread + startup semaphore. A
// single lock covers both the intrusive queues and group counts: a fast job
// cannot finish before it has been counted. User callbacks run outside it.
#include "fnv_native_tasklets.h"
#include "BSWin32TaskletData.h"
#include "BSTaskletManagerCallback.h"
#include <condition_variable>
#include <mutex>
#include <new>
#include <thread>
#include <system_error>
#include <intrin.h>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

class BSWin32TaskletGroupData {
public:
    BSWin32TaskletManager* owner;
    bool open = false;
    bool accepting = false;
    unsigned priority = 0;
    unsigned submitted = 0;
    unsigned completed = 0;
};

namespace {
using Job = BSWin32TaskletData;
using Group = BSWin32TaskletGroupData;
using Callback = BSTaskletManagerCallback;

static_assert(sizeof(Job) == (sizeof(void*) == 4 ? 24 : 40), "PC tasklet and queue link");
static_assert(sizeof(LockPrimitive) == sizeof(long), "interlocked task busy bit");

volatile long* Busy(Job& job) {
    return reinterpret_cast<volatile long*>(&job.kTaskDataLock.m_uiLockState);
}

struct Callbacks {
    Callback* items[16] = {};
    unsigned count = 0;
    bool Add(Callback* item) {
        if (!item || count == 16) return false;
        items[count++] = item;
        return true;
    }
    void Invoke() const {
        for (unsigned i = 0; i < count; ++i) items[i]->vf01();
    }
};
}

struct BSWin32TaskletManager::Workers {
    std::mutex lock;
    std::condition_variable work, finished;
    std::thread threads[6];
    DWORD ids[6] = {};
    unsigned count = 0;
    bool ready = false, stopping = false;
    Callbacks startup, quit;
    struct Queue { Job* head = nullptr; Job* tail = nullptr; } queues[64];
    unsigned queued = 0;

    // 00b02130 / 00b02460: lower priority indices first, FIFO within each.
    void Push(Job* job) {
        auto& queue = queues[job->m_pTaskletGroupData->priority];
        job->m_pTaskletData = nullptr;
        job->bYielding = false; // 00b021ce: clear on every enqueue, including a retry.
        if (queue.tail) queue.tail->m_pTaskletData = job;
        else queue.head = job;
        queue.tail = job;
        ++queued;
        work.notify_one();
    }

    Job* Pop() {
        for (auto& queue : queues) {
            if (!queue.head) continue;
            Job* job = queue.head;
            queue.head = job->m_pTaskletData;
            if (!queue.head) queue.tail = nullptr;
            job->m_pTaskletData = nullptr;
            --queued;
            return job;
        }
        std::terminate(); // queued and queue membership must agree.
    }

    void Finish(Job* job) {
        Group* group = job->m_pTaskletGroupData;
        job->m_pTaskletGroupData = nullptr;
        _InterlockedExchange(Busy(*job), 0);
        if (++group->completed == group->submitted) finished.notify_all();
    }

    void Run() {
        std::unique_lock<std::mutex> guard(lock);
        work.wait(guard, [&] { return ready || stopping; });
        if (!ready) return;
        guard.unlock();
        startup.Invoke();
        guard.lock();
        for (;;) {
            work.wait(guard, [&] { return queued || stopping; });
            if (!queued) break;
            Job* job = Pop();
            guard.unlock();
            if (!job->m_bFlagAfterTaskletGroup || job->StartTaskThread()) {
                job->m_bFlagAfterTaskletGroup = false;
                job->Process();
            }
            guard.lock();
            if (job->bYielding && !stopping) {
                Push(job);
                continue;
            }
            guard.unlock();
            job->OnComplete();
            guard.lock();
            Finish(job);
        }
        guard.unlock();
        quit.Invoke();
    }
};

// 006c78d0, 006c7850, 00b00ec0. The two empty default callbacks and true
// start predicate are the PC base slots at 00483710 and 008d0360. Derived
// path, obstacle and actor jobs supply their own Process.
BSTaskletData::BSTaskletData() : bYielding(false) {}
BSTaskletData::~BSTaskletData() = default;
bool BSTaskletData::StartTaskThread() { return true; }
void BSTaskletData::Process() {}
void BSTaskletData::OnComplete() {}
void BSTaskletData::TaskYield() { bYielding = true; }

BSWin32TaskletData::BSWin32TaskletData()
    : m_pTaskletGroupData(nullptr), m_bFlagAfterTaskletGroup(true), m_pTaskletData(nullptr) {}
BSWin32TaskletData::~BSWin32TaskletData() {
    while (_InterlockedCompareExchange(Busy(*this), 1, 0)) std::this_thread::yield();
    m_pTaskletGroupData = nullptr;
    _InterlockedExchange(Busy(*this), 0);
}

BSWin32TaskletManager::BSWin32TaskletManager(unsigned requested) : workers_(new Workers) {
    auto& w = *workers_;
    while (w.count < requested && w.count < 6) {
        try {
            auto& thread = w.threads[w.count];
            thread = std::thread(&Workers::Run, &w);
            w.ids[w.count++] = GetThreadId(thread.native_handle());
        } catch (const std::system_error&) {
            break; // 00b01d50 retains successfully created workers.
        }
    }
}
BSWin32TaskletManager::~BSWin32TaskletManager() {
    ShutdownThreads();
    delete workers_;
}

bool BSWin32TaskletManager::IsTaskletThread(unsigned id) {
    auto& w = *workers_;
    std::lock_guard<std::mutex> guard(w.lock);
    for (unsigned i = 0; i < w.count; ++i)
        if (id && w.ids[i] == id) return true;
    return false;
}

void BSWin32TaskletManager::SignalInstanceAvailable() {
    auto& w = *workers_;
    std::lock_guard<std::mutex> guard(w.lock);
    if (!w.stopping && !w.ready) {
        w.ready = true;
        w.work.notify_all();
    }
}

void BSWin32TaskletManager::ShutdownThreads() {
    auto& w = *workers_;
    {
        std::unique_lock<std::mutex> guard(w.lock);
        if (w.stopping) {
            w.finished.wait(guard, [&] { return !w.count; });
            return;
        }
        w.stopping = true;
        w.work.notify_all();
    }
    for (auto& thread : w.threads)
        if (thread.joinable()) thread.join();
    std::lock_guard<std::mutex> guard(w.lock);
    w.count = 0;
    w.finished.notify_all();
}

bool BSWin32TaskletManager::RegisterCallback(Callback* callback, bool onExit) {
    auto& w = *workers_;
    std::lock_guard<std::mutex> guard(w.lock);
    return !w.stopping && !w.ready && (onExit ? w.quit : w.startup).Add(callback);
}

bool BSTaskletManager_RegisterOnStartupCallback(Callback* callback) {
    return GetTaskletManager().RegisterCallback(callback, false);
}
bool BSTaskletManager_RegisterOnExitCallback(Callback* callback) {
    return GetTaskletManager().RegisterCallback(callback, true);
}

bool BSWin32TaskletManager::CreateTaskletGroup(Group*& group) {
    auto& w = *workers_;
    std::lock_guard<std::mutex> guard(w.lock);
    if (group || !w.count || w.stopping) return false;
    group = new (std::nothrow) Group{this};
    return group != nullptr;
}

bool BSWin32TaskletManager::OpenTaskletGroup(Group* group) {
    auto& w = *workers_;
    std::lock_guard<std::mutex> guard(w.lock);
    if (!group || group->owner != this || group->open || w.stopping) return false;
    group->submitted = group->completed = 0;
    group->open = group->accepting = true;
    return true;
}

bool BSWin32TaskletManager::SetPriority(Group* group, unsigned priority) {
    auto& w = *workers_;
    std::lock_guard<std::mutex> guard(w.lock);
    if (!group || group->owner != this || w.stopping) return false;
    group->priority = priority < 64 ? priority : 63;
    return true;
}

bool BSWin32TaskletManager::AddTasklet(Group* group, Job* task, bool last) {
    auto& w = *workers_;
    std::lock_guard<std::mutex> guard(w.lock);
    if (!group || group->owner != this || !group->accepting || !task || !w.ready || w.stopping)
        return false;
    if (_InterlockedCompareExchange(Busy(*task), 1, 0)) return false;
    task->m_pTaskletGroupData = group;
    if (last) group->accepting = false;
    ++group->submitted;
    w.Push(task);
    return true;
}

bool BSWin32TaskletManager::CloseTaskletGroup(Group* group) {
    auto& w = *workers_;
    std::lock_guard<std::mutex> guard(w.lock);
    if (!group || group->owner != this || !group->open) return false;
    group->accepting = false;
    return true;
}

void BSWin32TaskletManager::WaitForCompletion(Group* group) {
    auto& w = *workers_;
    std::unique_lock<std::mutex> guard(w.lock);
    if (!group || group->owner != this || !group->open) return;
    group->accepting = false;
    w.finished.wait(guard, [&] { return group->submitted == group->completed; });
    group->open = false;
}

void BSWin32TaskletManager::DeleteTaskletGroup(Group*& group) {
    if (!group || group->owner != this) return;
    WaitForCompletion(group);
    delete group;
    group = nullptr;
}

// Shared group lifecycle (006c08e0, 006c5ec0, 006c09d0, 006eb670).
bool BSTaskletGroup::Initialize() {
    auto& manager = GetTaskletManager();
    if (!manager.CreateTaskletGroup(data_)) return false;
    if (Open()) return true;
    manager.DeleteTaskletGroup(data_);
    return false;
}
bool BSTaskletGroup::Open() { return GetTaskletManager().OpenTaskletGroup(data_); }
bool BSTaskletGroup::AttachTask(Job* task, bool last) {
    return GetTaskletManager().AddTasklet(data_, task, last);
}
bool BSTaskletGroup::Close() { return GetTaskletManager().CloseTaskletGroup(data_); }
void BSTaskletGroup::WaitForCompletion() { GetTaskletManager().WaitForCompletion(data_); }
void BSTaskletGroup::Release() {
    if (data_) {
        Close();
        GetTaskletManager().DeleteTaskletGroup(data_);
    }
}
