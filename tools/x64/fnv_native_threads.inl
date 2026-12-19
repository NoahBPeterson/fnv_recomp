// BSThread on Windows (00aa6360..00aa6560). Keep Windows declarations local
// to this unit; the matching headers declare incompatible versions on Win64.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstddef>
#include <stdexcept>
#include <system_error>
#include "BSThread.h"
#include "ThreadSemaphore.h"

static_assert(sizeof(BSThreadCriticalSectionPC) == sizeof(CRITICAL_SECTION), "Windows critical section");
static_assert(alignof(BSThreadCriticalSectionPC) == alignof(CRITICAL_SECTION), "critical section alignment");
static_assert(offsetof(BSThreadCriticalSectionPC, SpinCount) == offsetof(CRITICAL_SECTION, SpinCount),
              "spin count is pointer sized");
static_assert(offsetof(BSThread, m_uiCreatedThreadId) == (sizeof(void*) == 4 ? 0x24 : 0x40),
              "Windows thread ID");
static_assert(sizeof(BSThread) == (sizeof(void*) == 4 ? 0x30 : 0x50), "BSThread");
static_assert(sizeof(ThreadSemaphore) == (sizeof(void*) == 4 ? 12 : 24), "worker semaphore");

namespace {
CRITICAL_SECTION* NativeLock(BSThread& owner) {
    return reinterpret_cast<CRITICAL_SECTION*>(&owner.CriticalSection);
}

DWORD WINAPI RunWorker(void* object) {
    return static_cast<BSThread*>(object)->ThreadProc();
}

[[noreturn]] void ThreadError(const char* operation) {
    throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), operation);
}
}

BSThread::BSThread()
    : CriticalSection{}, m_pThreadHandle(nullptr), m_pCurrentThreadHandle(nullptr),
      m_uiCreatedThreadId(0), m_uiCurrentThreadId(0), m_bThreadStarted(false), unk2D{} {
    InitializeCriticalSection(NativeLock(*this));
}

BSThread::~BSThread() {
    // The concrete owner signals and joins the thread before destruction.
    StopAndCloseHandle();
    DeleteCriticalSection(NativeLock(*this));
}

// 00aa64f0: also callable after a worker's completion signal, before destruction.
void BSThread::StopAndCloseHandle() {
    auto* lock = NativeLock(*this);
    EnterCriticalSection(lock);
    if (m_pThreadHandle) {
        m_bThreadStarted = false;
        CloseHandle(m_pThreadHandle);
        m_pThreadHandle = nullptr;
    }
    LeaveCriticalSection(lock);
}

unsigned int BSThread::ThreadProc() { return 0; } // 00ad87c0

void BSThread::Initialize(StackSize stack, const char* name, bool suspend) {
    if (m_pThreadHandle)
        return;
    m_pCurrentThreadHandle = GetCurrentThread();
    m_uiCurrentThreadId = GetCurrentThreadId();
    DWORD id = 0;
    // 00aa6430 resumes even a suspended creation before returning. Publish the
    // handle and ID before entry so workers can safely consult their own ID.
    m_pThreadHandle = CreateThread(nullptr, static_cast<SIZE_T>(stack), RunWorker,
                                   this, CREATE_SUSPENDED, &id);
    if (!m_pThreadHandle)
        ThreadError("BSThread CreateThread");
    m_uiCreatedThreadId = id;
    SetName(name);
    SetThreadPriority(THREAD_PRIORITY_BELOW_NORMAL);
    m_bThreadStarted = true;
    if (ResumeThread(m_pThreadHandle) == DWORD(-1)) {
        m_bThreadStarted = false;
        ThreadError("BSThread ResumeThread");
    }
    (void)suspend;
}

void BSThread::Initialize(int stack, const char* name, bool suspend) {
    Initialize(static_cast<StackSize>(stack), name, suspend);
}
void BSThread::SetName(const char* name) {
    if (!m_pThreadHandle || !name)
        return;
    using Describe = HRESULT (WINAPI*)(HANDLE, PCWSTR);
    static const auto describe = reinterpret_cast<Describe>(reinterpret_cast<void*>(
        GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "SetThreadDescription")));
    wchar_t wide[260];
    if (describe && MultiByteToWideChar(CP_ACP, 0, name, -1, wide, 260))
        describe(m_pThreadHandle, wide);
}
void BSThread::SetThreadPriority(int priority) {
    if (m_pThreadHandle)
        ::SetThreadPriority(m_pThreadHandle, priority);
}
// 00aa6550 is a bare return on PC. This is a console CPU index, not a
// Win32 priority or an affinity mask.
void BSThread::SetSchedulingPriority(unsigned int) {}
void BSThread::SetSchedulingPriority(int index) { SetSchedulingPriority(static_cast<unsigned>(index)); }
void BSThread::FUN_00aa6430(int stack, const char* name, bool suspend) { Initialize(stack, name, suspend); }
void BSThread::FUN_00aa6540(const char* name) { SetName(name); }
void BSThread::FUN_00aa6550(int index) { SetSchedulingPriority(index); }
void BSThread::FUN_00aa6550(unsigned index) { SetSchedulingPriority(index); }
void BSThread::FUN_00aa6560(int priority) { SetThreadPriority(priority); }

// 0078d3b0: binary semaphore, initially unavailable. A completion remains
// pending if the worker finishes before its owner reaches the wait.
ThreadSemaphore::ThreadSemaphore() : count(0), handle(CreateSemaphoreW(nullptr, 0, 1, nullptr)), limit(1) {
    if (!handle)
        ThreadError("worker CreateSemaphore");
}
ThreadSemaphore::~ThreadSemaphore() { CloseHandle(handle); }
void ThreadSemaphore::Signal() {
    InterlockedIncrement(&count);
    if (!ReleaseSemaphore(handle, 1, nullptr)) {
        const auto error = GetLastError();
        InterlockedDecrement(&count);
        throw std::system_error(static_cast<int>(error), std::system_category(), "worker ReleaseSemaphore");
    }
}
void ThreadSemaphore::Wait() {
    if (WaitForSingleObject(handle, INFINITE) != WAIT_OBJECT_0)
        ThreadError("worker WaitForSingleObject");
    InterlockedDecrement(&count);
}
