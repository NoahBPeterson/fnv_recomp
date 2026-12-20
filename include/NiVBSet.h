#pragma once

class NiVBBlock;

// 0x00e94650 uses the threshold at +0x30, past the partial NiVBSet
// declaration used in renderer records below. Keep that layout unchanged.
struct VBSet
{
    char _00[0x30];
    unsigned int m_uiThreshold;
    NiVBBlock* RemoveFirstNodeAtLeast(unsigned int uiSize);
    NiVBBlock* NiVBSet_CreateBlock(unsigned int uiSize);
    void InsertSortedNode(NiVBBlock* pkBlock);
    void* NiVBSet_AllocateChip(unsigned int uiSize, bool bForceNewBlock);
};

class NiVBSetBlockArray
{
public:
    unsigned int unk00;
    NiVBBlock** m_pData;

    void FUN_00a93c50(unsigned int);
};

// pdb: class NiVBSet, size 0x34 (here 0x24), 10 members
class NiVBSet
{
public:
    unsigned int m_uiPosition;
    char _04[8];
    unsigned int m_uiIndexCapacity;
    char _10[12];
    NiVBSetBlockArray m_kBlockArray;

    NiVBSet();
    ~NiVBSet();

    void Create(unsigned int key, void* val);
    void Create(unsigned int key, unsigned int val);
    void RemoveNode(NiVBBlock*);
    void NiVBSet_FreeBlock(NiVBBlock*);
    void FreeChip(unsigned int uiBlockIndex, unsigned int uiChipIndex);
};
