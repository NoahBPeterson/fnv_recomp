// 0082f610/6c0/760/790/7b0: one auto-reset event per media worker.
// Each command has two 32-bit values even when the thread handle is 64 bits.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <atomic>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <system_error>
#include "BSThread.h"
#include "hkMemoryRouter.h"
#include "fnv_native_media_threads.h"
#include "fnv_native_havok_system.h"

int DAT_011dd36c = 0;
namespace {
class MediaThread final : public BSThread {
public:
    HANDLE wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    int command[2]{};
    std::atomic<unsigned> state{1};
    // Native tasklet memory lives in TLS. Preserve the two owner slots and
    // thread ID, with the same layout as the other users of 00c80130.
    void* router = nullptr;
    void* scratch = nullptr;
    unsigned threadId = 0;

    MediaThread() {
        if (!wake)
            throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "media CreateEvent");
    }
    MediaThread(const MediaThread&) = delete;
    MediaThread& operator=(const MediaThread&) = delete;
    ~MediaThread() override {
        state.fetch_and(~1u);
        SetEvent(wake);
        if (m_bThreadStarted && WaitForSingleObject(m_pThreadHandle, INFINITE) != WAIT_OBJECT_0)
            std::terminate();
        CloseHandle(wake);
    }
    void Submit(int track, int channel) {
        auto* lock = reinterpret_cast<CRITICAL_SECTION*>(&CriticalSection);
        EnterCriticalSection(lock);
        command[0] = track;
        command[1] = channel;
        state.fetch_or(4u);
        SetEvent(wake);
        LeaveCriticalSection(lock);
    }
    unsigned ThreadProc() override {
        threadId = GetCurrentThreadId();
        state.fetch_or(2u);
        for (;;) {
            if (WaitForSingleObject(wake, INFINITE) != WAIT_OBJECT_0)
                std::terminate();
            if (!(state.load() & 1u))
                break;
            auto* lock = reinterpret_cast<CRITICAL_SECTION*>(&CriticalSection);
            EnterCriticalSection(lock);
            // A second submission can beat the reader to the lock after
            // the first wait. Consume the latest command only once.
            if (!(state.fetch_and(~4u) & 4u)) {
                LeaveCriticalSection(lock);
                continue;
            }
            int snapshot[2] = {command[0], command[1]};
            LeaveCriticalSection(lock);
            FnvHavok::AttachTaskletThread();
            auto* memory = hkMemoryRouter::getInstancePtr();
            router = memory;
            scratch = memory->stack().m_start.val();
            FalloutAudioMedia_ThreadProc(snapshot);
        }
        state.fetch_and(~2u);
        return 0; // FnvHavok's TLS destructor detaches before the join completes.
    }
};
static_assert(offsetof(MediaThread, command) == (sizeof(void*) == 4 ? 0x34 : 0x58), "media command");
static_assert(sizeof(MediaThread) == (sizeof(void*) == 4 ? 0x4c : 0x80), "media thread");

std::unique_ptr<MediaThread[]> workers;
std::atomic<int> nextTrack{1};
}

int FnvMedia::NextTrack() { return nextTrack.fetch_add(1); }
void FnvMedia::Signal(int track, int channel) {
    if (!workers || channel < 0 || channel >= 2)
        throw std::logic_error("Invalid media worker");
    workers[channel].Submit(track, channel);
}

void __cdecl FalloutAudioMedia_Startup() {
    if (workers)
        return;
    auto pending = std::make_unique<MediaThread[]>(2);
    for (int slot = 0; slot != 2; ++slot) {
        pending[slot].Initialize(BSThread::SMALL_STACK_SIZE,
            slot ? "FalloutAudioMedia (2/2)" : "FalloutAudioMedia (1/2)", false);
        pending[slot].SetThreadPriority(THREAD_PRIORITY_ABOVE_NORMAL);
        pending[slot].SetSchedulingPriority(0);
    }
    workers = std::move(pending);
}

void __cdecl FalloutAudioMedia_Shutdown() {
    workers.reset();
}
