// Exercise the actual Main queues and selected producers without linking the
// rest of the game. Replace only the game dispatch callback with a recorder.
#include "fnv_native_task_interface.h"
#include "fnv_native_bindings.inl"
#include <windows.h>
#include <cstdlib>
#include <cstdio>
#include <cstdint>
#include <thread>

using namespace FnvTasks;

// Run checks (including calls with side effects) even in release builds.
#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #condition); \
    std::exit(1); \
} } while (false)

static int expected, secondary, immediate, mixed;
static int marker;
static void* const address = &marker;

void TaskQueueInterface::TaskUnpackFunc(const BSPackedTask& task) {
    auto& slots = task.m_akPackedTaskVariantData;
    if (slots[0].iData == 99) {
        CHECK(!ProcessingThread());
        ++immediate;
        return;
    }
    CHECK(ProcessingThread() == GetCurrentThreadId());
    CHECK(!ShouldQueueMore());
    CHECK(slots[1].pData == address);
    switch (slots[0].iData) {
    case 1:
        CHECK(slots[2].iData == expected++);
        CHECK(static_cast<unsigned>(slots[3].iData) == 0xfeabcdefu);
        CHECK(slots[4].fData == 1.25f);
        CHECK(slots[5].bData && !slots[6].bData);
        CHECK(slots[7].pData == address);
        if (expected == 1) {
            const auto consumer = GetCurrentThreadId();
            std::thread producer([consumer] {
                CHECK(ProcessingThread() == consumer);
                GetInstance()->ProcessPackedTask(Make(2, address));
            });
            producer.join();
        }
        break;
    case 2:
        ++secondary;
        break;
    case 0x18:
        CHECK(slots[2].iData == 17 && slots[3].iData == 0);
        CHECK(slots[4].bData && !slots[5].bData);
        ++mixed;
        break;
    case 0x1e:
        CHECK(!slots[2].bData && slots[3].bData);
        ++mixed;
        break;
    default:
        CHECK(false);
    }
}

static void CheckBindings() {
    using FnvInput::Bindings;
    char path[MAX_PATH];
    DWORD length = GetFullPathNameA("test-controls.ini", MAX_PATH, path, nullptr);
    CHECK(length && length < MAX_PATH && GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES);
    Bindings saved;
    saved.Defaults(4, true);
    CHECK(saved.Get(0) == 0x11ff13 && saved.Get(4) == 0xff0011);
    const auto joystick = saved.keys[2 * Bindings::Count + 4];
    CHECK(joystick == 9);
    for (unsigned i = 0; i < Bindings::Count; ++i)
        saved.Set(i, 0x8000ffu + i * 0x10101u);
    CHECK(saved.keys[2 * Bindings::Count + 4] == joystick);
    CHECK(WritePrivateProfileStringA("Unrelated", "Keep", "123", path));
    CHECK(saved.Save(path));
    char value[32];
    CHECK(GetPrivateProfileStringA("Controls", "Forward", "", value, sizeof(value), path) == 8);
    CHECK(std::strcmp(value, "008000FF") == 0);
    CHECK(GetPrivateProfileIntA("Unrelated", "Keep", 0, path) == 123);
    Bindings loaded;
    loaded.Defaults(4, false);
    CHECK(loaded.Load(path));
    for (unsigned i = 0; i < Bindings::Count; ++i)
        CHECK(loaded.Get(i) == saved.Get(i) && loaded.keys[2 * Bindings::Count + i] == 0xff);
    CHECK(WritePrivateProfileStringA("Controls", "Forward", nullptr, path));
    CHECK(WritePrivateProfileStringA("Controls", "Back", "invalid", path));
    loaded.Defaults(4, true);
    CHECK(loaded.Load(path) && loaded.Get(0) == 0x11ff13 && loaded.Get(1) == 0x1fff14);
    std::puts("controls: 28 bindings, keyboard/mouse/controller round trip, joystick row preserved");
}

int main() {
    CheckBindings();
    if constexpr (sizeof(void*) == 8)
        CHECK(reinterpret_cast<uintptr_t>(address) > UINT32_MAX);
    CHECK(!TaskQueueInterface::GetInstance());
    {
        MainQueues single;
        CHECK(!TaskQueueInterface::GetInstance());
    }
    CHECK(!ShouldQueueMore() && !ProcessingThread());
    {
        MainQueues owner;
        owner.Start();
        auto* queue = TaskQueueInterface::GetInstance();
        CHECK(queue);
        auto* actor = reinterpret_cast<Actor*>(address);
        auto* ref = reinterpret_cast<TESObjectREFR*>(address);
        queue->QueueDismemberLimb(actor, 17, 0, true, false);
        queue->QueueSetOpenState(ref, false, true);
        for (int round = 0; round != 2; ++round) {
            for (int i = 0; i != 4096; ++i)
                queue->ProcessPackedTask(Make(1, address, 4096 * round + i, 0xfeabcdefu,
                                              1.25f, true, false, address));
            CHECK(ShouldQueueMore());
            EndInput();
            ProcessPrimary();
            BeginInput();
            CHECK(expected == 4096 * (round + 1) && mixed == 2);
            CHECK(secondary == round && !ProcessingThread() && !ShouldQueueMore());
            EndSecondaryInput();
            ProcessSecondary();
            BeginSecondaryInput();
            CHECK(secondary == 1);
        }
        SetActive(false);
        queue->ProcessPackedTask(Make(99));
        CHECK(immediate == 1 && !ShouldQueueMore());
        SetActive(true);
        queue->ProcessPackedTask(Make(99)); // Shutdown must discard, not dispatch.
        owner.Stop();
        CHECK(!TaskQueueInterface::GetInstance());
    }
    CHECK(immediate == 1);

    // Process must wait for the last producer, even with an empty FIFO.
    Queue::Storage storage;
    Queue q(storage, [](const BSPackedTask& task) {
        CHECK(task.m_akPackedTaskVariantData[1].pData == address);
        ++expected;
    });
    q.BeginInput();
    std::thread worker([&q] {
        Sleep(10);
        CHECK(q.Push(Make(1, address)));
        q.EndInput();
    });
    q.Process();
    worker.join();
    CHECK(expected == 8193 && !q.HasPendingWork());
    std::printf("tasks: FIFO=8192 delayed=1 secondary=%d immediate=%d mixed=%d shutdown=clean\n",
                secondary, immediate, mixed);
}
