#pragma once
#include "IOManager.h"
#include "IOTask.h"
#include <memory>
#include <unordered_map>
#include <vector>

namespace FnvStartup {

// 0x00528080/0x00528560. The key is two disk coordinates, not an address.
// Mutated on the world thread; the I/O worker only touches task data.
class CellRequests {
    using Ref = std::shared_ptr<IOTask>;
    std::unordered_map<unsigned, Ref> requests;

    static unsigned Key(int x, int y)
    {
        return (unsigned(static_cast<unsigned short>(x)) << 16) | static_cast<unsigned short>(y);
    }
    std::vector<Ref> Snapshot() const
    {
        std::vector<Ref> work;
        work.reserve(requests.size());
        for (const auto& entry : requests)
            work.push_back(entry.second);
        return work;
    }
public:
    bool Has(int x, int y) const { return requests.count(Key(x, y)) != 0; }
    int Count() const { return static_cast<int>(requests.size()); }

    // Take ownership even when the task could not be inserted.
    bool Submit(IOManager& io, int x, int y, IOTask* job)
    {
        job->AcquireReference();
        Ref held(job, [](IOTask* task) { task->BSTask_int64_DecRefCount(); });
        if (x < -32768 || x > 32767 || y < -32768 || y > 32767)
            return false;
        auto inserted = requests.emplace(Key(x, y), held);
        if (!inserted.second)
            return false;
        try {
            if (io.AddTask(job))
                return true;
        } catch (...) {
            requests.erase(inserted.first);
            throw;
        }
        requests.erase(inserted.first);
        return false;
    }
    void Remove(int x, int y, IOTask* owner)
    {
        auto entry = requests.find(Key(x, y));
        if (entry != requests.end() && entry->second.get() == owner)
            requests.erase(entry);
    }
    void Clear(IOManager& io)
    {
        for (auto& job : Snapshot())
            io.Cancel(job.get());
    }
    int TryCancel(IOManager& io)
    {
        int busy = 0;
        for (auto& job : Snapshot())
            if (!io.TryCancel(job.get()))
                ++busy;
        return busy;
    }
    void PostProcess(IOManager& io)
    {
        for (auto& job : Snapshot())
            io.ProcessReady(job.get());
    }
};
}
