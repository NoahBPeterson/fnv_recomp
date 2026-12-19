#pragma once
template<class T> class NiPointer;
class ActorPathingMessageQueue;
class PathingRequest;
class PathingLocation;
class FnvPathJob;
class PathManagerImpl;
class PathManager {
public:
    PathManager();
    ~PathManager();
    PathManager(const PathManager&) = delete;
    PathManager& operator=(const PathManager&) = delete;
    bool Initialize();
    void Release();
    void Update();
    void Pause();
    void Resume();
    bool QPaused();
    bool QIdle();
    void CancelCurrentPathsAndPause();
    bool BuildPath(NiPointer<PathingRequest>, NiPointer<ActorPathingMessageQueue>, bool);
    bool Queue(FnvPathJob* job); // takes ownership, including on rejection
private:
    PathManagerImpl* impl_ = nullptr;
};
PathManager* GetPathManager();

#include "BSWin32TaskletData.h"
// The worker owns a submitted job until both Process and OnComplete return.
// The frame thread performs deferred scene queries and deletes retired jobs.
class FnvPathJob : public BSWin32TaskletData {
public:
    explicit FnvPathJob(PathingRequest* request) : key(request) {}
    PathingRequest* const key;
    // PC 006e9fc0: complete now, yield for another worker pass, or
    // suspend until the main thread has performed the requested ray casts.
    enum Result { Complete, Retry, AwaitRays };
    virtual Result Search() = 0;
    virtual unsigned ComputeRays() = 0;
    virtual void Cancel() = 0;
    void Process() final;
    bool Busy();
private:
    friend class PathManagerImpl;
    PathManagerImpl* owner_ = nullptr;
    Result result_ = Retry;
};
