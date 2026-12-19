#pragma once

#include "BSWin32TaskletManager.h"
#include "BSWin32TaskletData.h"
#include <algorithm>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

// 006c5ce0 / 006c4f70 / 006c4540. The submitted list owns the tasks.
// Process reports a result BEFORE the worker has finished touching its task.
// Frame operations may wait for workers; a worker only takes the result lock.
class FnvObstacleBatch {
    using Job = BSWin32TaskletData;
    BSTaskletGroup group;
    std::mutex frame, results;
    std::vector<std::unique_ptr<Job>> submitted;
    std::vector<Job*> completed;
    bool open = false;

    bool Contains(Job* task) const {
        return std::any_of(submitted.begin(), submitted.end(),
                           [task](const std::unique_ptr<Job>& p) { return p.get() == task; });
    }

public:
    ~FnvObstacleBatch() { Drain(false); }

    bool Initialize() {
        std::lock_guard<std::mutex> guard(frame);
        if (!open) open = group.Initialize();
        return open;
    }

    // A rejected job is still owned by the caller, including after retry exhaustion.
    bool Submit(Job* task, bool background) {
        std::lock_guard<std::mutex> guard(frame);
        if (!open || !task) return false;
        {
            std::lock_guard<std::mutex> lock(results);
            if (Contains(task)) return false;
            submitted.emplace_back(task);
        }
        if (!background) {
            task->Process();
            return true;
        }
        for (unsigned i = 0; i < 100; ++i) {
            if (group.AttachTask(task)) return true;
            std::this_thread::yield();
        }
        std::lock_guard<std::mutex> lock(results);
        submitted.back().release();
        submitted.pop_back();
        return false;
    }

    void Complete(Job* task) {
        std::lock_guard<std::mutex> lock(results);
        if (Contains(task) && std::find(completed.begin(), completed.end(), task) == completed.end())
            completed.push_back(task);
    }

    unsigned Submitted() {
        std::lock_guard<std::mutex> lock(results);
        return static_cast<unsigned>(submitted.size());
    }
    unsigned Completed() {
        std::lock_guard<std::mutex> lock(results);
        return static_cast<unsigned>(completed.size());
    }

    bool Drain(bool reopen) {
        std::lock_guard<std::mutex> guard(frame);
        if (!open) return !reopen;
        group.Close();
        group.WaitForCompletion();
        std::vector<std::unique_ptr<Job>> retired;
        {
            std::lock_guard<std::mutex> lock(results);
            completed.clear();
            submitted.swap(retired);
        }
        retired.clear();
        open = reopen && group.Open();
        if (!open) group.Release();
        return !reopen || open;
    }
};
