// Native Gamebryo system/SDM lifetime. The order follows retail
// 0x00aa20b0/2170 and 0x00aa3050/3070, not the erroneous x86 shell types.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "NiAllocator.h"
#include "NiStandardAllocator.h"
#include "fnv_native_allocator.h"
#include "fnv_native_oei_io.h"
#include "fnv_native_sdm.h"

#include <array>
#include <cstdlib>
#include <cstring>
#include <new>

// The ten virtual slots in the PC BSNiAllocator have normal/external
// allocation, free and realloc slots, followed by lifetime and verify hooks.
NiAllocator::~NiAllocator() = default;
void* NiAllocator::vfn_04(unsigned& bytes, unsigned& alignment, int, bool, const char*, int, const char*)
{
    if (void* p = FnvMemory::Allocate(bytes, alignment))
    {
        // 0x00aa2240 clears the requested bytes. Do not write on OOM.
        std::memset(p, 0, bytes);
        return p;
    }
    return nullptr;
}
void NiAllocator::vf02(void* memory, int, size_t) { FnvMemory::Free(memory); }
void* NiAllocator::vf03(void* memory, unsigned& bytes, unsigned& alignment, int, bool, unsigned,
                       const char*, int, const char*)
{
    return FnvMemory::Reallocate(memory, bytes, alignment);
}
void* NiAllocator::Allocate(unsigned& bytes, unsigned& alignment, int event, bool accurate,
                            const char* file, int line, const char* function)
{
    return vfn_04(bytes, alignment, event, accurate, file, line, function);
}
void NiAllocator::Free(void* memory, int event, size_t bytes) { vf02(memory, event, bytes); }
void* NiAllocator::Realloc(void* memory, unsigned& bytes, unsigned& alignment, int event, bool accurate,
                           unsigned oldSize, const char* file, int line, const char* function)
{
    return vf03(memory, bytes, alignment, event, accurate, oldSize, file, line, function);
}
void NiAllocator::vf07() {} // These two BSNiAllocator slots point to the retail no-op at 0x00a29680.
void NiAllocator::vf08() {}
bool NiAllocator::vf09(const void*) { return true; } // Retail VerifyAddress at 0x00aa09d0.
void* NiAllocator::Allocate(unsigned bytes)
{
    unsigned alignment = 0;
    return vfn_04(bytes, alignment, 5, false, nullptr, -1, nullptr);
}
void NiAllocator::Deallocate(void* memory) { vf02(memory, 9, size_t(-1)); }

void* NiStandardAllocator::operator new(size_t bytes)
{
    if (auto* p = FnvMemory::Allocate(bytes))
        return p;
    throw std::bad_alloc();
}
void NiStandardAllocator::operator delete(void* p) noexcept { FnvMemory::Free(p); }

struct NiMemoryManagerState { NiAllocator* allocator; };
NiMemoryManagerState* DAT_011f6080 = nullptr; // Only the correctly typed legacy view is retained.

namespace {
struct Callbacks { FnvSdmCallback init, shutdown; };
enum class Phase : unsigned char { Down, Starting, Up, Stopping };
struct State {
    // The two retail callback tables each have 16 pointer slots.
    std::array<Callbacks, 16> libraries{};
    Callbacks root{};
    size_t count = 0;
    Phase phase = Phase::Down;
    NiMemoryManagerState memory{};
    FnvNiSystemDesc* system = nullptr;
    NiAllocator* active = nullptr;
};
State state;
SRWLOCK lifecycle = SRWLOCK_INIT;
thread_local bool dispatching = false;

struct Dispatch {
    // Callbacks may append libraries or query startup on the same thread.
    // Other threads cannot mutate the tables during init or teardown.
    bool first = !dispatching;
    Dispatch()
    {
        if (first)
        {
            AcquireSRWLockExclusive(&lifecycle);
            dispatching = true;
        }
    }
    ~Dispatch()
    {
        if (first)
        {
            dispatching = false;
            ReleaseSRWLockExclusive(&lifecycle);
        }
    }
};

NiAllocator& DefaultAllocator() noexcept
{
    static NiAllocator bethesda;
    return bethesda;
}

bool StartSystem(const FnvNiInitOptions* options)
{
    if (!FnvMemory::Initialize())
        return false;
    SYSTEM_INFO system{};
    LARGE_INTEGER frequency{};
    GetSystemInfo(&system);
    if (!system.dwNumberOfProcessors || !QueryPerformanceFrequency(&frequency) || frequency.QuadPart <= 0)
        return false;
    auto* storage = FnvMemory::Allocate(sizeof(FnvNiSystemDesc));
    if (!storage)
        return false;
    state.active = options && options->allocator ? options->allocator : &DefaultAllocator();
    state.memory.allocator = state.active;
    DAT_011f6080 = &state.memory;
    state.active->vf07();
    state.system = ::new (storage) FnvNiSystemDesc{system.dwNumberOfProcessors, static_cast<float>(frequency.QuadPart)};
    if (FnvOei::Start())
        return true;
    FnvMemory::Free(state.system);
    state.system = nullptr;
    state.active->vf08();
    state.active = nullptr;
    state.memory.allocator = nullptr;
    DAT_011f6080 = nullptr;
    return false;
}

void StopSystem()
{
    FnvOei::Stop();
    FnvMemory::Free(state.system);
    state.system = nullptr;
    if (state.active)
        state.active->vf08();
    state.active = nullptr;
    state.memory.allocator = nullptr;
    DAT_011f6080 = nullptr;
}

void ErrorAndExit()
{
    MessageBoxA(nullptr, "Could not initialize the Gamebryo system services.", "Startup Error", MB_OK | MB_ICONERROR);
    std::exit(EXIT_FAILURE);
}
}

namespace FnvSdm {
bool Start(const FnvNiInitOptions* options)
{
    Dispatch lock;
    if (state.phase != Phase::Down)
        return state.phase == Phase::Up;
    state.phase = Phase::Starting;
    const int previous = FnvMemory::SetContext(15);
    if (!StartSystem(options))
    {
        FnvMemory::SetContext(previous);
        state.phase = Phase::Down;
        return false;
    }
    if (const auto root = state.root.init)
        root();
    // A library can add another library while the initial dispatch is running.
    for (size_t i = 0; i < state.count; ++i)
        if (const auto init = state.libraries[i].init)
            init();
    FnvMemory::SetContext(previous);
    state.phase = Phase::Up;
    return true;
}
bool Running() noexcept { Dispatch lock; return state.phase == Phase::Up; }
const FnvNiSystemDesc* SystemDesc() noexcept { Dispatch lock; return state.system; }
NiAllocator& Allocator() noexcept
{
    Dispatch lock;
    return state.active ? *state.active : DefaultAllocator();
}
}

void NiStaticDataManager_SetRootLibrary(FnvSdmCallback init, FnvSdmCallback shutdown)
{
    Dispatch lock;
    state.root = {init, shutdown};
}
void NiStaticDataManager_AddLibrary(FnvSdmCallback init, FnvSdmCallback shutdown)
{
    Dispatch lock;
    if (state.phase == Phase::Stopping)
        return;
    for (size_t i = 0; i < state.count; ++i)
        if (state.libraries[i].init == init && state.libraries[i].shutdown == shutdown)
            return;
    if (state.count == state.libraries.size())
        std::abort(); // Do not overwrite the adjacent root/option state as the x86 arrays would.
    state.libraries[state.count++] = {init, shutdown};
    if (state.phase == Phase::Up && init)
        init();
}
void NiStaticDataManager_Init(void* options)
{
    if (!FnvSdm::Start(static_cast<const FnvNiInitOptions*>(options)))
        ErrorAndExit();
}
namespace fnv_00aa2170 {
void NiStaticDataManager_Shutdown()
{
    Dispatch lock;
    if (state.phase != Phase::Up)
        return;
    state.phase = Phase::Stopping;
    for (size_t i = 0; i < state.count; ++i)
        if (const auto shutdown = state.libraries[i].shutdown)
            shutdown();
    if (const auto root = state.root.shutdown)
        root();
    StopSystem();
    state.phase = Phase::Down;
}
}
