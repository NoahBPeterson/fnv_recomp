// PC 0047d0b0 / 006eaa30 / 006eb820. The process-wide manager owns its
// implementation from Initialize to Release, not the entire CRT lifetime.
#include "fnv_native_paths.h"
#include "fnv_native_tasklets.h"
#include "AutoMemContext.h"
#include "MEM_CONTEXT.h"
#include <memory>
#include <mutex>
#include <vector>

class PathManagerImpl {
public:
    enum Phase { Running, Pausing, Paused, Resuming };
    BSTaskletGroup group;
    std::recursive_mutex frame;
    std::mutex gate;
    Phase phase = Running;
    unsigned readers = 0;
    bool cancelling = false;
    std::vector<std::unique_ptr<FnvPathJob>> requests;

    bool Submit(std::unique_ptr<FnvPathJob> job) {
        std::lock_guard<std::recursive_mutex> guard(frame);
        if (!job || !job->key || cancelling) return false;
        for (auto& item : requests)
            if (item->key == job->key) return false;
        job->owner_ = this;
        requests.emplace_back(std::move(job));
        if (group.AttachTask(requests.back().get())) return true;
        requests.pop_back();
        return false;
    }

    // 006eae40. A pause prevents further readers immediately. Only the
    // frame thread changes Pausing to Paused, after the last reader leaves.
    void Update() {
        std::lock_guard<std::recursive_mutex> guard(frame);
        {
            std::lock_guard<std::mutex> state(gate);
            if (phase == Pausing && !readers) phase = Paused;
            else if (phase == Resuming) phase = Running;
        }
        unsigned casts = 0;
        for (auto it = requests.begin(); it != requests.end();) {
            auto& job = **it;
            if (!job.Busy()) {
                if (job.result_ == FnvPathJob::Complete) {
                    it = requests.erase(it);
                    continue;
                }
                if (casts <= 10 && job.result_ == FnvPathJob::AwaitRays) {
                    casts += job.ComputeRays();
                    if (casts <= 10) group.AttachTask(&job);
                }
            }
            ++it;
        }
    }

    // 006eb440. Stop admission, drain the workers, then cancel only jobs
    // that did not already deliver a result. The same group can be reopened.
    void Drain(bool reopen) {
        std::lock_guard<std::recursive_mutex> guard(frame);
        {
            std::lock_guard<std::mutex> state(gate);
            cancelling = true;
            phase = Paused;
        }
        group.Close();
        group.WaitForCompletion();
        for (auto& job : requests)
            if (job->result_ != FnvPathJob::Complete) job->Cancel();
        requests.clear();
        if (reopen) {
            group.Open();
            std::lock_guard<std::mutex> state(gate);
            cancelling = false;
        } else group.Release();
    }
};

bool FnvPathJob::Busy() {
    return _InterlockedCompareExchange(
        reinterpret_cast<volatile long*>(&kTaskDataLock.m_uiLockState), 0, 0) != 0;
}
void FnvPathJob::Process() {
    {
        std::lock_guard<std::mutex> guard(owner_->gate);
        if (owner_->cancelling) return;
        if (owner_->phase != PathManagerImpl::Running) {
            TaskYield();
            return;
        }
        ++owner_->readers;
    }
    result_ = Search();
    std::lock_guard<std::mutex> guard(owner_->gate);
    --owner_->readers;
    if (result_ == Retry && !owner_->cancelling) TaskYield();
}

PathManager* GetPathManager() {
    // The manager must release its group before the pool's static destructor.
    GetTaskletManager();
    static PathManager instance;
    return &instance;
}

PathManager::PathManager() = default;
PathManager::~PathManager() { Release(); }

bool PathManager::Initialize() {
    if (impl_) return true;
    AutoMemContext context(0x2d, true, "PathManager.cpp", 1386);
    auto next = std::make_unique<PathManagerImpl>();
    if (!next->group.Initialize()) return false;
    impl_ = next.release();
    return true;
}

void PathManager::Release() {
    std::unique_ptr<PathManagerImpl> state(impl_);
    impl_ = nullptr;
    if (state) state->Drain(false);
}

bool PathManager::Queue(FnvPathJob* raw) {
    std::unique_ptr<FnvPathJob> job(raw);
    return impl_ && impl_->Submit(std::move(job));
}

void PathManager::Update() {
    if (impl_) impl_->Update();
}

void PathManager::Pause() {
    if (!impl_) return;
    std::lock_guard<std::mutex> guard(impl_->gate);
    if (impl_->phase == PathManagerImpl::Running) impl_->phase = PathManagerImpl::Pausing;
    if (impl_->phase == PathManagerImpl::Resuming) impl_->phase = PathManagerImpl::Paused;
}
void PathManager::Resume() {
    if (!impl_) return;
    std::lock_guard<std::mutex> guard(impl_->gate);
    if (impl_->phase == PathManagerImpl::Pausing) impl_->phase = PathManagerImpl::Running;
    if (impl_->phase == PathManagerImpl::Paused) impl_->phase = PathManagerImpl::Resuming;
}
bool PathManager::QIdle() {
    if (!impl_) return true;
    std::lock_guard<std::mutex> guard(impl_->gate);
    return impl_->phase == PathManagerImpl::Running;
}
bool PathManager::QPaused() {
    if (!impl_) return true;
    std::lock_guard<std::mutex> guard(impl_->gate);
    return impl_->phase == PathManagerImpl::Paused;
}
void PathManager::CancelCurrentPathsAndPause() {
    if (impl_) impl_->Drain(true);
}
