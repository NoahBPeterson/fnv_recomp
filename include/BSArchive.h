#pragma once

#include "BSArchiveHeader.h"
#include "BSFileEntry.h"

// Runtime BSA folder (0x10 on Win32). Its array owns the individual file
// records; their addresses are also the keys used by the texture palette.
class ArchiveEntry
{
public:
    ArchiveEntry()
    {
        m_uiCount = 0;
        m_pFiles = 0;
    }
    void SetFiles(BSFileEntry* apFiles)
    {
        m_pFiles = apFiles;
    }
    unsigned int m_uiHashLow;   // +0x00
    unsigned int m_uiHashHigh;  // +0x04
    unsigned int m_uiCount;     // +0x08 file count
    BSFileEntry* m_pFiles;      // +0x0c on Win32
};

// RTTI: BSArchive has the single base BSArchiveHeader. Archive's constructor (0x00af7eb0) builds it at +0x160:
// the BSArchiveHeader constructor 0x00afd8b0, then the folder record array at +0x24 set to 0.
// pdb: class BSArchive, size 0x28, bases: BSArchiveHeader, 1 members
class BSArchive : public BSArchiveHeader
{
public:
    BSArchive()
    {
        pDirectories = 0;
    }
    void SetFiles(unsigned int auiIndex, BSFileEntry* apFiles)
    {
        pDirectories[auiIndex].SetFiles(apFiles);
    }
    unsigned int GetFileCount(unsigned int auiIndex)
    {
        return pDirectories[auiIndex].m_uiCount;
    }

    ArchiveEntry* pDirectories;  // +0x24 folder records (0x10 each) // src: XBOX_RETAIL_PDB +0x24 (old: pEntries)
};
