// Names of nested/template specializations use the canonical generator identifier mapping.
#ifndef FNV_BGSSAVELOADFILE_H
#define FNV_BGSSAVELOADFILE_H

#include <cstddef>
class BSFile;
#pragma pack(push, 4)
class SaveLoadFile
{
  public:
    char m_cFileName[260];          // +0x0, 260 bytes
    BSFile* pFile;                  // +0x104, 4 bytes
    unsigned int m_uiBufferSize;    // +0x108, 4 bytes
    unsigned int m_uiFilePosition;  // +0x10C, 4 bytes
    // void __cdecl SaveLoadFile::*(const char*, bool, unsigned int)
    // void __cdecl SaveLoadFile::*()
    // unsigned int __cdecl SaveLoadFile::*(void*, unsigned int)
    // unsigned int __cdecl SaveLoadFile::*(const void*, unsigned int)
    // bool __cdecl SaveLoadFile::*()
    // unsigned int __cdecl SaveLoadFile::*()
    // unsigned int __cdecl SaveLoadFile::*()
    // void __cdecl SaveLoadFile::*(int)
    // void __cdecl SaveLoadFile::*(int)
    // const char* __cdecl SaveLoadFile::*()
    // SaveLoadFile* __cdecl SaveLoadFile::*(const char*, bool, unsigned int)
    // void __cdecl SaveLoadFile::*(const char*)
    // const char* __cdecl SaveLoadFile::*()
    // BSFile* __cdecl SaveLoadFile::*()
    // unsigned int __cdecl SaveLoadFile::*()
    // void* __cdecl SaveLoadFile::*(unsigned int)
    SaveLoadFile(const char*, bool, unsigned int);
    unsigned int Read(void*, unsigned int);
    unsigned int Write(const void*, unsigned int);
    unsigned int GetFilePosition();
    void SeekSet(int);
};
#pragma pack(pop)
static_assert(sizeof(SaveLoadFile) == 268 + sizeof(BSFile*));
static_assert(offsetof(SaveLoadFile, m_cFileName) == 0);
static_assert(offsetof(SaveLoadFile, pFile) == 260);
static_assert(offsetof(SaveLoadFile, m_uiBufferSize) == 260 + sizeof(BSFile*));
static_assert(offsetof(SaveLoadFile, m_uiFilePosition) == 264 + sizeof(BSFile*));

unsigned int GetSizeTypeForSize(unsigned int value);
unsigned int GetSizeTypeSize(unsigned int sizeType);
void WriteValueByType(SaveLoadFile* file, unsigned int value, unsigned int sizeType);
void WriteSaveBytes(SaveLoadFile* file, const void* data, unsigned int size);
#endif
