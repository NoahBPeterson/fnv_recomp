#pragma once

#include "QueuedFileEntry.h"
#include "NiTexture.h"

// The PC texture pointer and flags follow QueuedFileEntry (+30 and +34).
// This port's base has additional archive ownership fields. Keep them separate.
class QueuedTexture : public QueuedFileEntry
{
public:
    QueuedTexture(const char* name, int priority);
    QueuedTexture(BSFileEntry* entry, int priority);
    QueuedTexture(NiTexture* texture, int priority);
    ~QueuedTexture() override;
    void Run() override;
    void Finish() override;
    void Cancel(BS_TASK_STATE state, void* owner) override;
    bool GetDescription(char* description, unsigned int capacity) override;
    void DispatchToManager() override;
    unsigned char GetFileIndex() override;

    bool GetLoadDegraded() const;
    void SetLoadDegraded(bool value);
    bool GetInQueuedTextureMap() const;
    void SetInQueuedTextureMap(bool value);
    NiPointer<NiTexture> spTexture;
    enum : unsigned char { Cached = 1, Degraded = 2, InQueueMap = 4 };
    unsigned char flags;

private:
    void UnlinkFromQueue();
};

typedef char QueuedTextureAfterEntry[(offsetof(QueuedTexture, spTexture) == sizeof(QueuedFileEntry)) ? 1 : -1];
typedef char QueuedTextureFlagOffset[(offsetof(QueuedTexture, flags) == sizeof(QueuedFileEntry) + sizeof(void*)) ? 1 : -1];

unsigned int __cdecl NiTexture_GetLoadMethod();
void __cdecl NiTexture_SetLoadMethod(unsigned int method);
