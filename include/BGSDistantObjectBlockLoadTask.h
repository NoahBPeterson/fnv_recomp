#pragma once

#include "QueuedFileEntry.h"
#include "NiAVObject.h"

class BGSDistantObjectBlock;
class TESWorldSpace;

// pdb: class BGSDistantObjectBlockLoadTask, size 0x58, bases: QueuedFileEntry, 10 members
class BGSDistantObjectBlockLoadTask : public QueuedFileEntry
{
public:
    BGSDistantObjectBlockLoadTask(BGSDistantObjectBlock* block, TESWorldSpace* world,
                                  int x, int y, int level, bool postApocalypse, bool highPriority, bool stingerVersion);

    virtual ~BGSDistantObjectBlockLoadTask();
    void Run() override;
    void Finish() override;
    void Cancel(BS_TASK_STATE state, void* parent) override;
    bool GetDescription(char* description, unsigned int bufferSize) override;
    void DispatchToManager() override;
    void OnChildCompletion() override;
    unsigned char GetFileIndex() override;

    union
    {
        unsigned int unk30;
        unsigned char m_bDone;
        bool bFadeQueuedCur;
    };
    union { int iX; int m_iX; };
    union { int iY; int m_iY; };
    union { int iLevel; int m_iZ; };
    BGSDistantObjectBlock* pBlock; // src: XBOX_RETAIL_PDB +0x40 (old: m_pParent)
    TESWorldSpace* pWorldSpace; // src: XBOX_RETAIL_PDB +0x44 (old: m_pContainingWorldspace)
    NiPointer<NiAVObject> spMesh; // src: XBOX_RETAIL_PDB +0x48 (old: m_spNode)
    NiPointer<NiAVObject> spNode; // src: XBOX_RETAIL_PDB +0x4c (old: m_spLand)
    unsigned char bCanceled; // src: XBOX_RETAIL_PDB +0x50 (old: m_bLoadComplete)
    union { bool m_bLOD; bool bSkipLoad; };
    unsigned char unk52[2];
    int unk54;
};
