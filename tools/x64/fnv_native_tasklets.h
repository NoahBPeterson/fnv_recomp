#pragma once

class BSWin32TaskletGroupData;
class BSWin32TaskletData;
class BSTaskletManagerCallback;

// The matching CreateTaskletGroup(int&) is an output *pointer*, not a group
// number (00b00a80 -> 00b02010). A BSTaskletGroup owns exactly one such slot.
class BSTaskletManager {
public:
    virtual void ShutdownThreads() = 0;
    virtual bool IsTaskletThread(unsigned int id) = 0;
    virtual bool CreateTaskletGroup(BSWin32TaskletGroupData*& group) = 0;
    virtual bool OpenTaskletGroup(BSWin32TaskletGroupData* group) = 0;
    virtual bool AddTasklet(BSWin32TaskletGroupData* group, BSWin32TaskletData* task, bool last) = 0;
    virtual bool CloseTaskletGroup(BSWin32TaskletGroupData* group) = 0;
    virtual void DeleteTaskletGroup(BSWin32TaskletGroupData*& group) = 0;
    virtual void SignalInstanceAvailable() = 0;
protected:
    ~BSTaskletManager() = default;
};

class BSWin32TaskletManager final : public BSTaskletManager {
public:
    explicit BSWin32TaskletManager(unsigned int workers);
    ~BSWin32TaskletManager();
    BSWin32TaskletManager(const BSWin32TaskletManager&) = delete;
    BSWin32TaskletManager& operator=(const BSWin32TaskletManager&) = delete;

    void ShutdownThreads() override;
    bool IsTaskletThread(unsigned int id) override;
    bool CreateTaskletGroup(BSWin32TaskletGroupData*& group) override;
    bool OpenTaskletGroup(BSWin32TaskletGroupData* group) override;
    bool AddTasklet(BSWin32TaskletGroupData* group, BSWin32TaskletData* task, bool last) override;
    bool CloseTaskletGroup(BSWin32TaskletGroupData* group) override;
    void DeleteTaskletGroup(BSWin32TaskletGroupData*& group) override;
    void SignalInstanceAvailable() override;
    bool RegisterCallback(BSTaskletManagerCallback* callback, bool onExit);
    bool SetPriority(BSWin32TaskletGroupData* group, unsigned int priority);
    void WaitForCompletion(BSWin32TaskletGroupData* group);
private:
    struct Workers;
    Workers* workers_;
};

BSWin32TaskletManager& GetTaskletManager();
bool BSTaskletManager_RegisterOnStartupCallback(BSTaskletManagerCallback*);
bool BSTaskletManager_RegisterOnExitCallback(BSTaskletManagerCallback*);

class BSTaskletGroup {
public:
    BSTaskletGroup() = default;
    BSTaskletGroup(const BSTaskletGroup&) = delete;
    BSTaskletGroup& operator=(const BSTaskletGroup&) = delete;
    ~BSTaskletGroup() { Release(); }
    bool Initialize();
    bool Open();
    bool AttachTask(BSWin32TaskletData* task, bool last = false);
    bool Close();
    void WaitForCompletion();
    void Release();
private:
    BSWin32TaskletGroupData* data_ = nullptr;
};

static_assert(sizeof(BSTaskletGroup) == sizeof(void*), "one native task group pointer");
