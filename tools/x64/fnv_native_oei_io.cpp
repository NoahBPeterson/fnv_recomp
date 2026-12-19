// OEI::IO::initialize (0x00aa7eb0), ThreadProc (0x00aa8430), synchronous
// requests (0x00aa85c0/8610/8660/8740), terminate (0x00aa81d0).
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "fnv_native_oei_io.h"
#include "CountingSemaphore.h"

#include <climits>

CountingSemaphore::CountingSemaphore() : CountingSemaphore(0, 20) {}
CountingSemaphore::CountingSemaphore(int count) : CountingSemaphore(count, 65535) {}
CountingSemaphore::CountingSemaphore(unsigned count) : CountingSemaphore(count, 65535u) {}
CountingSemaphore::CountingSemaphore(unsigned count, unsigned maxCount)
    : CountingSemaphore(count <= INT_MAX ? static_cast<int>(count) : -1,
                        maxCount <= INT_MAX ? static_cast<int>(maxCount) : -1) {}
CountingSemaphore::CountingSemaphore(int count, int maxCount)
    : iCount(count), hSemaphore(CreateSemaphoreW(nullptr, count, maxCount, nullptr)), m_iMaximumCount(maxCount) {}
CountingSemaphore::~CountingSemaphore() { if (hSemaphore) CloseHandle(hSemaphore); }

void CountingSemaphore::Signal()
{
    if (!hSemaphore)
        return;
    auto* count = reinterpret_cast<volatile LONG*>(&iCount);
    InterlockedIncrement(count);
    if (!ReleaseSemaphore(hSemaphore, 1, nullptr))
        InterlockedDecrement(count);
}
void CountingSemaphore::Wait()
{
    if (hSemaphore && WaitForSingleObject(hSemaphore, INFINITE) == WAIT_OBJECT_0)
        InterlockedDecrement(reinterpret_cast<volatile LONG*>(&iCount));
}
bool CountingSemaphore::Test()
{
    if (!hSemaphore || WaitForSingleObject(hSemaphore, 0) != WAIT_OBJECT_0)
        return false;
    InterlockedDecrement(reinterpret_cast<volatile LONG*>(&iCount));
    return true;
}

namespace FnvOei {
namespace {
enum class Operation { Seek, Read, Write };
struct Request {
    Operation operation;
    std::FILE* file;
    void* out = nullptr;
    const void* data = nullptr;
    size_t bytes = 0;
    std::int64_t offset = 0;
    int origin = 0;
    int positionResult = -1;
    size_t transferResult = 0;
    bool complete = false;
    Request* next = nullptr;
};

SRWLOCK gate = SRWLOCK_INIT;
CONDITION_VARIABLE workAvailable = CONDITION_VARIABLE_INIT;
CONDITION_VARIABLE completed = CONDITION_VARIABLE_INIT;
CONDITION_VARIABLE stateChanged = CONDITION_VARIABLE_INIT;
Request* head = nullptr;
Request* tail = nullptr;
HANDLE worker = nullptr;
DWORD workerId = 0;
bool stopping = false;

class Lock {
public:
    Lock() { AcquireSRWLockExclusive(&gate); }
    ~Lock() { ReleaseSRWLockExclusive(&gate); }
};

void Execute(Request& request) noexcept
{
    switch (request.operation)
    {
    case Operation::Seek:
        request.positionResult = _fseeki64(request.file, request.offset, request.origin);
        break;
    case Operation::Read:
        request.transferResult = std::fread(request.out, 1, request.bytes, request.file);
        break;
    case Operation::Write:
        request.transferResult = std::fwrite(request.data, 1, request.bytes, request.file);
        break;
    }
}

DWORD WINAPI Loop(void*)
{
    // The original raises the serialized worker's scheduling priority by one.
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
    using DescribeThread = HRESULT (WINAPI*)(HANDLE, PCWSTR);
    const auto describe = reinterpret_cast<DescribeThread>(reinterpret_cast<void*>(
        GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "SetThreadDescription")));
    if (describe)
        describe(GetCurrentThread(), L"Serialized IO Thread");
    for (;;)
    {
        Request* request;
        {
            Lock lock;
            while (!head && !stopping)
                SleepConditionVariableSRW(&workAvailable, &gate, INFINITE, 0);
            if (!head) // Finish accepted requests before joining the thread.
                return 0;
            request = head;
            head = head->next;
            if (!head)
                tail = nullptr;
        }
        Execute(*request);
        {
            Lock lock;
            request->complete = true;
            WakeAllConditionVariable(&completed);
        }
    }
}

void Submit(Request& request) noexcept
{
    {
        Lock lock;
        if (GetCurrentThreadId() != workerId)
        {
            while (stopping)
                SleepConditionVariableSRW(&stateChanged, &gate, INFINITE, 0);
            if (worker)
            {
                if (tail)
                    tail->next = &request;
                else
                    head = &request;
                tail = &request;
                WakeConditionVariable(&workAvailable);
                while (!request.complete)
                    SleepConditionVariableSRW(&completed, &gate, INFINITE, 0);
                return;
            }
        }
    }
    Execute(request);
}
}

bool Start() noexcept
{
    Lock lock;
    while (stopping)
        SleepConditionVariableSRW(&stateChanged, &gate, INFINITE, 0);
    if (!worker)
        worker = CreateThread(nullptr, 0, Loop, nullptr, 0, &workerId);
    return worker != nullptr;
}

void Stop() noexcept
{
    HANDLE join;
    {
        Lock lock;
        if (GetCurrentThreadId() == workerId)
            return;
        while (stopping)
            SleepConditionVariableSRW(&stateChanged, &gate, INFINITE, 0);
        if (!worker)
            return;
        join = worker;
        stopping = true;
        WakeConditionVariable(&workAvailable);
    }
    WaitForSingleObject(join, INFINITE);
    CloseHandle(join);
    {
        Lock lock;
        worker = nullptr;
        workerId = 0;
        stopping = false;
        WakeAllConditionVariable(&stateChanged);
    }
}

bool Running() noexcept { Lock lock; return worker && !stopping; }
unsigned long WorkerId() noexcept { Lock lock; return workerId; }

int Seek(std::FILE* file, std::int64_t offset, int origin) noexcept
{
    if (!file || (origin != SEEK_SET && origin != SEEK_CUR && origin != SEEK_END))
        return -1;
    Request request{Operation::Seek, file};
    request.offset = offset;
    request.origin = origin;
    Submit(request);
    return request.positionResult;
}
size_t Read(void* out, size_t bytes, std::FILE* file) noexcept
{
    if (!file || !out || !bytes)
        return 0;
    Request request{Operation::Read, file};
    request.out = out;
    request.bytes = bytes;
    Submit(request);
    return request.transferResult;
}
size_t Write(const void* data, size_t bytes, std::FILE* file) noexcept
{
    if (!file || !data || !bytes)
        return 0;
    Request request{Operation::Write, file};
    request.data = data;
    request.bytes = bytes;
    Submit(request);
    return request.transferResult;
}
}

// Remaining recovered callers spell the signed fseek thunk by its PC address.
int FUN_00aa85c0(void* stream, int offset, int origin)
{
    return FnvOei::Seek(static_cast<std::FILE*>(stream), offset, origin);
}
