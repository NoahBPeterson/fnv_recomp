#include "fnv_native_havok_system.h"
#include "fnv_native_havok_memory.h"
#include "AutoMemContext.h"

#include <array>
#include <cstdint>
#include <mutex>
#include <new>
#include <stdexcept>

namespace {
constexpr int Register = 1;
constexpr int SetupStack = 2;
constexpr int All = Register | SetupStack;
constexpr int TaskletScratchBytes = 0x5000;
alignas(16) char mainScratch[0x60000];

void CheckFlags(hkMemorySystem::Flags flags)
{
    if (flags.m_iFlags & ~All)
        throw std::invalid_argument("Unknown Havok memory-system flags");
}

// AMD64 backend for the hkFreeListMemorySystem startup/thread interface.
// Per-router heap and temp allocations use the tracked Bethesda allocator,
// not the still-unported x86 block cache and solver reserve.
class NativeMemorySystem final : public hkMemorySystem {
    struct Slot {
        bhkMemoryAllocator heap;
        hkMemoryRouter* router = nullptr;
        void* stack = nullptr;
        bool stackReady = false;
    };

public:
    hkMemoryRouter* Start(int workerStackBytes)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (GetMonitorStream() == this) {
            if (workerStackBytes != stackBytes_)
                throw std::logic_error("Havok worker stack size cannot change while running");
            return &main_;
        }
        if (GetMonitorStream())
            throw std::logic_error("Another Havok memory system is installed");
        FrameInfo info;
        // 0x00C68230 uses the Bethesda-supplied stack and skips the reserve.
        info.m_stackSize = workerStackBytes;
        auto* router = CreateMainLocked(info, Flags(Register));
        router->setTemp(router->m_heap);
        router->setSolver(router->m_heap);
        FnvHavok::SetStackMemory(router->stack(), mainScratch, static_cast<int>(sizeof(mainScratch)));
        ReplaceInstance(this);
        return router;
    }

    void Stop()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (GetMonitorStream() != this)
            return;
        QuitMainLocked(Flags(All));
        ReplaceInstance(nullptr);
    }

    hkMemoryRouter* CreateMemoryRouter(const FrameInfo& info, Flags flags) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return CreateMainLocked(info, flags);
    }

    void MainQuit(Flags flags) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        QuitMainLocked(flags);
        if ((flags.m_iFlags & Register) && GetMonitorStream() == this)
            ReplaceInstance(nullptr);
    }

    void InitializeThreadRouter(hkMemoryRouter* router, const char* name, Flags flags) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        CheckFlags(flags);
        if (!running_ || !router || router == &main_)
            throw std::logic_error("Invalid Havok worker router");
        InitRouterLocked(*router, name, flags);
    }

    void ThreadQuit(hkMemoryRouter* router, Flags flags) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        CheckFlags(flags);
        if (!running_ || !router || router == &main_)
            throw std::logic_error("Invalid Havok worker router");
        QuitRouterLocked(*router, flags);
    }

    void RegisterTasklet(hkMemoryRouter& router)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!running_ || tasklets_ == 16)
            throw std::logic_error("Havok tasklet router table is unavailable");
        InitRouterLocked(router, "bhkTaskletThread", Flags(Register));
        ++tasklets_;
    }

    void ReleaseTasklet(hkMemoryRouter& router)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        QuitRouterLocked(router, Flags(Register));
        --tasklets_;
    }

private:
    Slot* Find(const hkMemoryRouter& router)
    {
        for (auto& slot : slots_)
            if (slot.router == &router)
                return &slot;
        return nullptr;
    }

    hkMemoryRouter* CreateMainLocked(const FrameInfo& info, Flags flags)
    {
        CheckFlags(flags);
        if (running_ || !(flags.m_iFlags & Register) || info.m_stackSize < 0 || info.m_solverBufferSize < 0)
            throw std::logic_error("Invalid Havok main router initialization");
        if ((flags.m_iFlags & SetupStack) && info.m_solverBufferSize)
            throw std::logic_error("Havok solver reserve is not ported");
        stackBytes_ = info.m_stackSize;
        InitRouterLocked(main_, "main", flags);
        running_ = true;
        return &main_;
    }

    void QuitMainLocked(Flags flags)
    {
        CheckFlags(flags);
        if (!running_)
            return;
        for (const auto& slot : slots_)
            if (slot.router && slot.router != &main_)
                throw std::logic_error("Havok workers must detach before the main router");
        QuitRouterLocked(main_, flags);
        if (flags.m_iFlags & Register)
            running_ = false;
    }

    void InitRouterLocked(hkMemoryRouter& router, const char* name, Flags flags)
    {
        const bool registration = (flags.m_iFlags & Register) != 0;
        const bool setupStack = (flags.m_iFlags & SetupStack) != 0;
        if (!registration && !setupStack)
            return;
        if (!name)
            throw std::invalid_argument("Havok router requires a thread name");
        Slot* slot = Find(router);
        if (registration) {
            if (slot || router.m_heap || router.getUserData() || router.stack().m_start.val())
                throw std::logic_error("Havok router is already registered");
            for (auto& candidate : slots_)
                if (!candidate.router) {
                    slot = &candidate;
                    break;
                }
            if (!slot)
                throw std::runtime_error("Havok router table is full");
        } else if (!slot || slot->stackReady || router.stack().m_start.val()) {
            throw std::logic_error("Havok stack initialization requires a registered router without a stack");
        }

        // Nothing is published before the potentially failing allocation.
        void* stack = setupStack && stackBytes_ ? allocator_.blockAlloc(stackBytes_) : nullptr;
        if (setupStack && stackBytes_ && !stack)
            throw std::bad_alloc{};
        if (registration) {
            slot->router = &router;
            router.setHeap(&slot->heap);
            router.setDebug(&allocator_);
            router.setGlobal(&allocator_);
            router.setUserData(slot);
        }
        if (setupStack) {
            slot->stack = stack;
            slot->stackReady = true;
            FnvHavok::SetStackMemory(router.stack(), stack, stackBytes_);
            router.setTemp(&slot->heap);
            router.setSolver(&allocator_);
        }
    }

    void QuitRouterLocked(hkMemoryRouter& router, Flags flags)
    {
        if (!flags.m_iFlags)
            return;
        auto* slot = Find(router);
        if (!slot)
            throw std::logic_error("Havok router belongs to another memory system");
        if (hkMemoryRouter::getInstancePtr() == &router)
            throw std::logic_error("Detach Havok TLS before releasing its router");
        if (!(flags.m_iFlags & SetupStack) && (flags.m_iFlags & Register) && slot->stackReady)
            throw std::logic_error("Release the Havok stack before unregistering its router");
        if (flags.m_iFlags & SetupStack) {
            if (slot->stack)
                allocator_.blockFree(slot->stack, stackBytes_);
            slot->stack = nullptr;
            slot->stackReady = false;
            router.setTemp(nullptr);
            router.setSolver(nullptr);
            FnvHavok::SetStackMemory(router.stack(), nullptr, 0);
        }
        if (flags.m_iFlags & Register) {
            slot->router = nullptr;
            router = hkMemoryRouter{};
        }
    }

    std::mutex mutex_;
    bhkMemoryAllocator allocator_;
    std::array<Slot, 32> slots_{}; // Retail free-list system allows 32 routers, including main.
    hkMemoryRouter main_;
    int stackBytes_ = 0;
    unsigned tasklets_ = 0;
    bool running_ = false;
};

NativeMemorySystem& System()
{
    static NativeMemorySystem instance;
    return instance;
}

struct TaskletThreadMemory {
    hkMemoryRouter router;
    void* scratch = nullptr;

    ~TaskletThreadMemory()
    {
        if (!scratch)
            return;
        if (hkMemoryRouter::getInstancePtr() == &router && hkBaseSystem_quitThread() != 0)
            std::terminate();
        router.heap().blockFree(scratch, TaskletScratchBytes);
        System().ReleaseTasklet(router);
    }
};
}

hkMemorySystem::~hkMemorySystem() = default;

void FnvHavok::SetStackMemory(hkStackMemory& stack, void* buffer, int bytes)
{
    if (bytes < 0 || (!buffer && bytes) || reinterpret_cast<std::uintptr_t>(buffer) % 16)
        throw std::invalid_argument("Invalid Havok stack buffer");
    stack.m_start = buffer;
    stack.m_next = buffer;
    stack.m_end = bytes ? static_cast<char*>(buffer) + bytes : buffer;
}

hkMemoryRouter* FnvHavok::StartMemorySystem(int workerStackBytes) { return System().Start(workerStackBytes); }
void FnvHavok::StopMemorySystem() { System().Stop(); }

void FnvHavok::AttachTaskletThread()
{
    thread_local TaskletThreadMemory memory;
    if (memory.scratch) {
        if (hkMemoryRouter::getInstancePtr() != &memory.router)
            throw std::logic_error("Havok tasklet router was detached prematurely");
        return;
    }
    if (hkMemoryRouter::getInstancePtr())
        throw std::logic_error("Havok tasklet thread already has a router");
    AutoMemContext context(16);
    auto& system = System();
    system.RegisterTasklet(memory.router);
    if (hkBaseSystem_initThread(&memory.router) != 0) {
        system.ReleaseTasklet(memory.router);
        throw std::runtime_error("Could not attach the Havok tasklet router");
    }
    memory.scratch = memory.router.heap().blockAlloc(TaskletScratchBytes);
    if (!memory.scratch) {
        if (hkBaseSystem_quitThread() != 0)
            std::terminate();
        system.ReleaseTasklet(memory.router);
        throw std::bad_alloc{};
    }
    SetStackMemory(memory.router.stack(), memory.scratch, TaskletScratchBytes);
}
