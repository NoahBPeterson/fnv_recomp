#pragma once

// Main owns this manager's lifetime. Frame and interface callers only need
// the operations, never the byte offsets of the worker or event tables.
class BSLinearTaskThread;
class hkMemoryRouter;
class MobileObjectTaskletData;
namespace FnvAI {
using Task = void (__cdecl*)();
using MakeWorker = BSLinearTaskThread* (*)(Task);
void CreateThreads();
void PrepareWorkerFiles();
void AttachWorker(hkMemoryRouter& router, void*& scratch, const char* name, int bytes);
void DetachWorker(hkMemoryRouter& router, void*& scratch, int bytes);

// Actor tasklets (008c94e0 / 008ca070) use a different pool from the
// linear frame workers. Main publishes one complete batch at a time.
void CreateActorWorkers();
void DispatchActors(MobileObjectTaskletData* const* jobs, unsigned count, bool rendering);
void WaitForActors();
void DestroyActorWorkers();
void ProcessActorJob(MobileObjectTaskletData* job, unsigned id);
void InitPackageLocations();
void UpdateActors();
void StartRenderActors();
void WaitRenderActors();

void RunAnimations();
void UpdateCellAnimations(float frameTime);
void UpdateCellMainThread();

// PC 00453860: world animation and reference unload share one recursive lock.
class WorldUpdateGuard {
public:
    WorldUpdateGuard();
    explicit WorldUpdateGuard(bool enabled);
    ~WorldUpdateGuard();
    WorldUpdateGuard(const WorldUpdateGuard&) = delete;
    WorldUpdateGuard& operator=(const WorldUpdateGuard&) = delete;
private:
    bool held;
};
void CreateWorkers(MakeWorker make, Task first, Task second, unsigned hw1, unsigned hw2);
void DestroyThreads();
void StartThreads();
void WaitForThreads();
bool Running();
unsigned FirstThreadId();
void SignalStage(unsigned worker, unsigned stage);
void WaitForStage(unsigned worker, unsigned stage);
void SetStage(unsigned worker, unsigned stage);
int CurrentStage(unsigned worker);
void SetMainRendering(bool value);
void WaitMainRendering();
bool MainRendering();
bool ShouldQueue3DTask(unsigned mainThread, bool threaded);
}

bool __cdecl AILinearTaskThreadManager_ShouldQueue3DTask();
