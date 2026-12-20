#pragma once

#include "NiObject.h"
#include "ShadowSceneNode.h"

class ShadowSceneNode;

// pdb: class NiAdditionalGeometryData, size 0x2c, bases: NiObject, 6 members
class NiAdditionalGeometryData : public NiObject
{
  public:
    struct NiAGDDataStream
    {
        unsigned char flags;
        unsigned int type;
        unsigned int unitSize;
        unsigned int totalSize;
        unsigned int stride;
        unsigned int blockIndex;
        unsigned int blockOffset;
    };

    class NiAGDDataBlock
    {
      public:
        // Vtable 0x0109cf58. The packed renderer overrides the buffer methods.
        virtual ~NiAGDDataBlock();
        virtual void* AllocateBuffer(unsigned int bytes);
        virtual void LockBuffer(void* buffer, unsigned int bytes);
        virtual void UnlockBuffer(void* buffer, unsigned int bytes);
        virtual void FreeBuffer(void* buffer);
        static void* operator new(size_t size) noexcept;
        static void operator delete(void* block) noexcept;

        unsigned int size = 0;
        unsigned char* data = nullptr;
        bool ownsData = false;
        bool oldFormat; // written by LoadBinary, not the base block factory
    };

    virtual bool IsPacked() const;
    virtual NiAGDDataBlock* CreateNiAGDDataBlock();

    unsigned short GetVertexCount() const;
    void SetVertexCount(unsigned short usVertices);
    bool HasGeometryProperty() const;
    void CopyDataMembers(const NiAdditionalGeometryData* pkSrc);
    void ReserveDataStreams(unsigned int ItemUpdateArray);
    unsigned int GetDataStreamCount() const;
    void* GetDataStream(unsigned int uiIndex);
    bool IsDataStreamValid(unsigned int uiIndex) const;

    static ShadowSceneNode* __cdecl GetShadowSceneNodeForIndex(int index);
    static ShadowSceneNode* __cdecl GetShadowSceneNodeForIndex(unsigned int index);

    void* LockDataBlock(unsigned int index, unsigned int& size);
    void UnlockDataBlock(unsigned int index);
    bool GetDataStream(unsigned int index, unsigned char*& data, unsigned int& type, unsigned short& count,
                       unsigned int& totalSize, unsigned int& unitSize, unsigned int& stride);
    bool __thiscall NiAdditionalGeometryData_IsEqual(const NiAdditionalGeometryData*);
    void* FUN_00537cb0(unsigned int flags);

    unsigned int m_uiRevision;
    unsigned short m_usVertexCount;
    unsigned int m_uiStreamCount;
    NiAGDDataStream* m_pkStreams;
    unsigned int unk18;
    // Embedded NiTPrimitiveArray<NiAGDDataBlock*> storage; the stream
    // accessors only borrow the entries and never resize or delete them.
    void* m_pBlockArrayVTable;
    NiAGDDataBlock** m_ppkBlocks;
    unsigned short m_usBlockCapacity;
    unsigned short m_usBlockCount;
    unsigned short m_usBlockEffectiveSize;
    unsigned short m_usBlockGrowBy;
};
