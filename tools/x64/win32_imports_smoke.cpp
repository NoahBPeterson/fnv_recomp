// Exercise the actual Win32 handle operations in the extracted worker methods.
// Only observe the unrelated arena/debugger callbacks and substitute deterministic
// clock values at the boundary of the two selected save header records.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include "BSTaskThread.h"

static DWORD namedId;
static volatile LONG runs;
static ArenaOwner* observedArena;
static HANDLE closed[3];
static unsigned closedCount;

void EnsureArenaAllocated(ArenaOwner* owner)
{
    assert(!owner->arena && !owner->buffer);
    observedArena = owner;
}

void __cdecl SetDebuggerThreadName(unsigned long id, const char* name)
{
    assert(!strcmp(name, "worker"));
    namedId = id;
}

static BOOL WINAPI RecordClose(HANDLE handle)
{
    assert(closedCount < 3);
    closed[closedCount++] = handle;
    BOOL result = ::CloseHandle(handle);
    assert(result);
    return result;
}

static unsigned utcReads, localReads;
static void UTC(SYSTEMTIME* t)
{
    ++utcReads;
    *t = {2020, 12, 4, 31, 23, 59, 58, 997};
}
static void Local(SYSTEMTIME* t)
{
    ++localReads;
    *t = {2021, 1, 5, 1, 1, 59, 58, static_cast<WORD>(localReads)};
}

struct HeaderLog;
#define CloseHandle RecordClose
#define GetSystemTime UTC
#define GetLocalTime Local
#include "import_bodies.inl"
#undef GetLocalTime
#undef GetSystemTime
#undef CloseHandle

static_assert(sizeof(BSTaskThread) == 0x30 && offsetof(BSTaskThread, HavokThreadMemory) == 0x24);
static_assert(offsetof(SaveHeader, firstSaveUTC) == 0x98 && offsetof(SaveHeader, firstSaveRevision) == 0xa8);

struct Worker final : BSTaskThread
{
    explicit Worker(const char* name) : BSTaskThread(0, name) {}
    void ThreadUpdate() override
    {
        assert(GetCurrentThreadId() == iThreadID && observedArena == &HavokThreadMemory);
        InterlockedIncrement(&runs);
    }
};

static void CheckWorker(const char* name)
{
    runs = namedId = closedCount = 0;
    observedArena = nullptr;
    HANDLE thread, start, pause;
    {
        Worker w(name);
        thread = w.hThreadHandle;
        start = w.kStartSemaphore.hSemaphore;
        pause = w.PauseSemaphore.hSemaphore;
        assert(thread && start && pause && runs == 0);
        assert(w.uiOwnerThreadID == w.iThreadID && w.iThreadID == GetThreadId(thread));
        assert(namedId == (name ? w.iThreadID : 0));
        assert(w.kStartSemaphore.iCount == 0 && w.kStartSemaphore.iMaxCount == 0x7fffffff);
        assert(w.PauseSemaphore.iCount == 1 && w.PauseSemaphore.iMaxCount == 1);
        assert(WaitForSingleObject(start, 0) == WAIT_TIMEOUT);
        assert(WaitForSingleObject(pause, 0) == WAIT_OBJECT_0);
        assert(WaitForSingleObject(pause, 0) == WAIT_TIMEOUT);
        assert(ResumeThread(thread) == 1);
        assert(WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0);
        assert(runs == 1);
    }
    assert(closedCount == 3 && closed[0] == thread && closed[1] == pause && closed[2] == start);
}

struct Times
{
    SYSTEMTIME first;
    unsigned revision;
    SYSTEMTIME current;
};
static_assert(sizeof(Times) == 36);
static unsigned written;
void SaveHeader::Write(void* file, const void* data, unsigned size)
{
    assert(size <= sizeof(Times) - written);
    memcpy(static_cast<char*>(file) + written, data, size);
    written += size;
}

int main()
{
    CheckWorker(nullptr);
    CheckWorker("worker");
    struct Record { unsigned key; FILETIME time; };
    Record a{99, {0xffffffffu, 3}}, b{1, {0, 4}}, c{0, a.time};
    assert(CompareRecordFileTimes(&a, &b) < 0 && CompareRecordFileTimes(&b, &a) > 0);
    assert(CompareRecordFileTimes(&a, &c) == 0);

    SaveHeader h{};
    for (unsigned i = 1; i <= 2; ++i)
    {
        Times t{};
        written = 0;
        h.revision = static_cast<unsigned char>(6 + i);
        h.TESSaveLoadGame_SaveHeader(&t, nullptr);
        assert(written == sizeof(t) && utcReads == 1 && localReads == i);
        assert(t.first.wYear == 2020 && t.first.wMilliseconds == 997 && t.revision == 7);
        assert(t.current.wYear == 2021 && t.current.wMilliseconds == i);
    }
    puts("Win32: suspended workers, handle order, FILETIME ordering and two save clock records OK");
}
