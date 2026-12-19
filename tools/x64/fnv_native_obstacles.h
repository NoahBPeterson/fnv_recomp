#pragma once

class TESObjectREFR;
class ObstacleTaskData;
class NavMeshInfo;
class ObstacleData;
class bhkRigidBody;

class NavMeshObstacleManager {
    struct State;
    State* state;
    NavMeshObstacleManager();
    ~NavMeshObstacleManager();
    NavMeshObstacleManager(const NavMeshObstacleManager&) = delete;
    NavMeshObstacleManager& operator=(const NavMeshObstacleManager&) = delete;
public:
    bool Initialize();
    void Release();
    void ClearAllObstacles();
    void BodyChanged(bhkRigidBody* body, bool active);
    void BodyRemoved(bhkRigidBody* body);
    void TrackObstacle(ObstacleData* obstacle);
    static NavMeshObstacleManager* __cdecl GetSingleton();
    void AddObstacleReference(TESObjectREFR*); // @ref 0x006c0f10 AddObstacleReference@NavMeshObstacleManager
    void RemoveObstacleReference(TESObjectREFR*); // @ref 0x006c0dc0 RemoveObstacleReference@NavMeshObstacleManager
    void Update();
    void AddProcessedTask(ObstacleTaskData*);
    void ResetObstacles();
    unsigned int GetProcessedTaskCount();
    unsigned int GetBackgroundTaskCount();
    bool ClearBackgroundTasks();
    ObstacleTaskData* TaskForMesh(NavMeshInfo* info);
    void QueueObstacleTasks();
    void ClearObstacles();
    void RemoveObstaclesForReference(unsigned int);
    bool ProcessObstacleTask(ObstacleTaskData*);
    bool HasPendingTasks() const;
    void ProcessActivatedObstacles();
    void ProcessDeactivatedObstacles();
    void NavMeshObstacleManager_AddObstacleForReference(TESObjectREFR*);
    void NavMeshObstacleManager_RemoveObstacleForReference(TESObjectREFR*); // 0x006c0c80 (thiscall; called from TESObjectCELL code)
    void NavMeshObstacleManager_QueueUpdateAllObstacle();
    void NavMeshObstacleManager_OnDoorRemove(TESObjectREFR* apDoorRef);
};
