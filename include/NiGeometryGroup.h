#pragma once

#include "NiMemObject.h"

class NiGeometryBufferData;
class NiGeometryData;
class NiScreenTexture;
class NiVBBlock;
class NiVBDynamicSet;
struct IDirect3DVertexBuffer9;

// PC 0x00537d60, 0x00e94e30: both types of set and the unshared
// allocator use the same record. The owning set selects the release policy.
class NiVBChip : public NiMemObject
{
public:
    unsigned int m_uiIndex = 0;
    union
    {
        NiVBBlock* m_pkBlock = nullptr;
        NiVBDynamicSet* m_pkDynamicSet;
    };
    IDirect3DVertexBuffer9* m_pkVB = nullptr;
    unsigned int m_uiOffset = 0;
    unsigned int m_uiLockFlags = 0;
    unsigned int m_uiSize = 0;
    NiVBChip* m_pkNextChip = nullptr;
    NiVBChip* m_pkPrevChip = nullptr;
};

#ifndef _WIN64
static_assert(sizeof(NiVBChip) == 0x20);
static_assert(offsetof(NiVBChip, m_pkVB) == 0x08);
static_assert(offsetof(NiVBChip, m_uiOffset) == 0x0c);
static_assert(offsetof(NiVBChip, m_uiLockFlags) == 0x10);
static_assert(offsetof(NiVBChip, m_uiSize) == 0x14);
#endif

// pdb: class NiGeometryGroup, size 0xc, 2 members
class NiGeometryGroup : public NiMemObject
{
public:
    NiGeometryGroup();

    virtual void Purge();
    virtual void vf01(NiScreenTexture*);
    virtual void vf02();
    virtual void vf03(NiGeometryData*);
    virtual void vf04(void*);
    virtual void vf05(NiGeometryData*);
    virtual NiVBChip* CreateChip(NiGeometryBufferData*, unsigned int) = 0;
    virtual void ReleaseChip(NiGeometryBufferData*, unsigned int) = 0;
    virtual void vf08();
    virtual ~NiGeometryGroup();

    void AddObject(NiGeometryBufferData*);
    void RemoveObject(NiGeometryBufferData*);
    void RemoveAndDeleteBuffer(NiGeometryData*);

    unsigned int m_uiRefCount;
    void* m_pkD3DDevice; // src: XBOX_RETAIL_PDB +0x8 (old: m_pD3DDevice)
};
