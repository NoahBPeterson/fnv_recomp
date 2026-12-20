#pragma once

#include "BSTaskArena.h"

// RTTI: no bases, vftable 0x010c1844 (slot 0 destructor 0x00c3f130, slot 1 pure); constructor 0x00c42dd0,
// destructor 0x00c42f00. Size 0x30 (BackgroundCloneThread's own members start there).
// pdb: class BSTaskThread, size 0x30, 5 members
class BSTaskThread
{
public:
    // Semaphore built inline by the constructor (count, CreateSemaphore handle, maximum).
    struct Semaphore
    {
        Semaphore(long initial, long maximum);
        ~Semaphore();
        Semaphore(const Semaphore&) = delete;
        Semaphore& operator=(const Semaphore&) = delete;
        long iCount;
        void* hSemaphore;
        long iMaxCount;
    };

    BSTaskThread(unsigned int aiProcessor, const char* apThreadName);
    virtual ~BSTaskThread();
    virtual void ThreadUpdate() = 0;
    static unsigned long __stdcall ThreadProc(void* context);

    void* hThreadHandle; // src: XBOX_RETAIL_PDB +0x4 (old: hThread)
    unsigned long iThreadID; // DWORD at +0x08, filled by CreateThread
    Semaphore kStartSemaphore;
    Semaphore PauseSemaphore; // src: XBOX_RETAIL_PDB +0x18 (old: kDoneSemaphore)
    ArenaOwner HavokThreadMemory;
    unsigned int uiOwnerThreadID;
};
