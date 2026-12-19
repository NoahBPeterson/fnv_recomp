#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "CountingSemaphore.h"
#include "fnv_native_allocator.h"
#include "fnv_native_ni_allocator.h"
#include "fnv_native_oei_io.h"
#include "fnv_native_sdm.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <thread>

namespace {
std::array<char, 64> trace{};
size_t cursor = 0;
bool checked = true;
bool added = false;

bool Check(bool condition, const char* expression, unsigned line)
{
    if (!condition)
        std::fprintf(stderr, "SDM check line %u failed: %s (trace %s)\n", line, expression, trace.data());
    return condition;
}
#define CHECK(test) if (!Check((test), #test, __LINE__)) return false

void Record(char event)
{
    if (cursor < trace.size() - 1)
        trace[cursor++] = event;
    else
        checked = false;
}

struct RecordingAllocator : NiAllocator {
    void vf07() override { Record('M'); }
    void vf08() override { Record('m'); }
};

void RootInit()
{
    const auto* info = FnvSdm::SystemDesc();
    checked &= info && info->processors > 0 && info->performanceFrequency > 0 && FnvOei::Running() &&
               FnvOei::WorkerId() != GetCurrentThreadId() && FnvMemory::Context() == 15;
    Record('R');
}
void RootStop() { checked &= FnvOei::Running(); Record('r'); }
void AddedInit() { Record('C'); }
void AddedStop() { Record('c'); }
void InitA()
{
    Record('A');
    if (!added)
    {
        added = true;
        NiStaticDataManager_AddLibrary(AddedInit, AddedStop);
    }
}
void StopA() { checked &= FnvOei::Running(); Record('a'); }
void InitB() { Record('B'); }
void StopB() { Record('b'); }
void LateInit() { Record('D'); }
void LateStop() { Record('d'); }

bool TestIo()
{
    std::FILE* file = nullptr;
    CHECK(!tmpfile_s(&file) && file);
    const char payload[] = "New Vegas AMD64 serialized I/O";
    char result[sizeof(payload)]{};
    CHECK(FnvOei::Write(payload, sizeof(payload), file) == sizeof(payload));
    CHECK(!FnvOei::Seek(file, -5, SEEK_END));
    CHECK(FnvOei::Read(result, 5, file) == 5 && std::memcmp(result, payload + sizeof(payload) - 5, 5) == 0);
    CHECK(!FnvOei::Seek(file, 0, SEEK_SET));
    CHECK(FnvOei::Read(result, sizeof(result), file) == sizeof(result) && std::memcmp(result, payload, sizeof(result)) == 0);
    CHECK(FnvOei::Read(result, 1, file) == 0 && FnvOei::Seek(file, 0, 100) != 0);
    CHECK(!std::fclose(file));
    return true;
}

bool TestLifecycle()
{
    CHECK(!FnvSdm::Running() && !FnvOei::Running() && TestIo());
    RecordingAllocator alloc;
    FnvNiInitOptions options{&alloc};
    NiStaticDataManager_SetRootLibrary(RootInit, RootStop);
    NiStaticDataManager_AddLibrary(InitA, StopA);
    NiStaticDataManager_AddLibrary(InitB, StopB);
    const int context = FnvMemory::SetContext(23);
    CHECK(FnvSdm::Start(&options) && checked && !std::strcmp(trace.data(), "MRABC"));
    CHECK(&FnvSdm::Allocator() == &alloc && FnvMemory::Context() == 23);
    const auto worker = FnvOei::WorkerId();
    CHECK(worker && worker != GetCurrentThreadId() && FnvSdm::Start() && FnvOei::WorkerId() == worker);
    CHECK(!std::strcmp(trace.data(), "MRABC"));
    NiStaticDataManager_AddLibrary(InitA, StopA); // no duplicate initialization
    NiStaticDataManager_AddLibrary(LateInit, LateStop);
    CHECK(!std::strcmp(trace.data(), "MRABCD"));

    unsigned size = 301, alignment = 256;
    auto* memory = static_cast<unsigned char*>(FnvSdm::Allocator().Allocate(size, alignment, 13, false, nullptr, -1, nullptr));
    CHECK(memory && reinterpret_cast<uintptr_t>(memory) % alignment == 0 && !memory[0] && !memory[300]);
    memory[300] = 19;
    size = 700;
    memory = static_cast<unsigned char*>(FnvSdm::Allocator().Realloc(memory, size, alignment, 14, false, 301, nullptr, -1, nullptr));
    CHECK(memory && reinterpret_cast<uintptr_t>(memory) % alignment == 0 && memory[300] == 19);
    FnvSdm::Allocator().Free(memory, 16, size_t(-1));
    CHECK(!FnvMemory::Size(memory));

    std::atomic<unsigned> passes{0};
    std::array<std::thread, 4> clients;
    for (auto& client : clients)
        client = std::thread([&]() {
            for (unsigned i = 0; i != 20; ++i)
                if (TestIo())
                    ++passes;
        });
    for (auto& client : clients)
        client.join();
    CHECK(passes == 80);

    fnv_00aa2170::NiStaticDataManager_Shutdown();
    fnv_00aa2170::NiStaticDataManager_Shutdown();
    CHECK(checked && !std::strcmp(trace.data(), "MRABCDabcdrm"));
    CHECK(!FnvSdm::Running() && !FnvOei::Running() && !FnvOei::WorkerId() && !FnvSdm::SystemDesc());
    CHECK(&FnvSdm::Allocator() != &alloc && TestIo());
    CHECK(FnvSdm::Start() && FnvSdm::Running() && FnvOei::Running() && TestIo());
    fnv_00aa2170::NiStaticDataManager_Shutdown();
    CHECK(!FnvOei::Running() && !std::strcmp(trace.data(), "MRABCDabcdrmRABCDabcdr"));
    FnvMemory::SetContext(context);
    return true;
}

bool TestSemaphore()
{
    CountingSemaphore sem(0, 1);
    CHECK(sem.hSemaphore && sem.iCount == 0 && !sem.Test());
    sem.Signal();
    sem.Signal(); // The full condition must not inflate the reported count.
    CHECK(sem.iCount == 1 && sem.Test() && sem.iCount == 0 && !sem.Test());
    std::thread signal([&sem] { sem.Signal(); });
    sem.Wait();
    signal.join();
    CHECK(!sem.Test() && sem.iCount == 0);
    return true;
}
}

int main()
{
    if (!TestSemaphore() || !TestLifecycle())
        return 1;
    std::puts("AMD64 Gamebryo SDM: ordered startup/shutdown, allocator slots, 80 concurrent serialized I/O round-trips, and restart passed.");
    return 0;
}
