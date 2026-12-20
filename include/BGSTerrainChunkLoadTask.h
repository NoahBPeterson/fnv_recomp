#pragma once

#include "QueuedFileEntry.h"

class TESWorldSpace;
class BGSTerrainChunk;

void BGSTerrainChunk_BuildChunkFileName(char* output, TESWorldSpace* world, int level, short cellX, short cellY);

#pragma pack(push, 4)
// The PC task is 0x60 bytes. Native QueuedFileEntry owns extra archive state;
// use the base size, not hard-coded retail displacements, for task fields.
class BGSTerrainChunkLoadTask : public QueuedFileEntry
{
public:
    BGSTerrainChunkLoadTask(BGSTerrainChunk* block, TESWorldSpace* space, int x, int y, int level);

    virtual ~BGSTerrainChunkLoadTask();
    void Run() override;
    void Finish() override;
    void Cancel(BS_TASK_STATE state, void* parent) override;
    bool GetDescription(char* description, unsigned int bufferSize) override;
    void DispatchToManager() override;
    void OnChildCompletion() override;
    unsigned char GetFileIndex() override;

    void CopyTerrain(NiPointer<NiAVObject>& output) const;
    void CopyReflection(NiPointer<NiAVObject>& output) const;
    void CopyRoot(NiPointer<NiAVObject>& output) const;

    bool unk30;
    unsigned char unk31[3];
    int iX;
    int iY;
    int iLevel;
    BGSTerrainChunk* owner;
    TESWorldSpace* world;
    NiPointer<NiAVObject> terrain;
    NiPointer<NiAVObject> water;
    NiPointer<NiAVObject> reflectiveWater;
    NiPointer<NiAVObject> root;
    bool bCanceled;
    unsigned char unk59[7];
};
#pragma pack(pop)
