#include "../../../../../include/MemoryManagerGlobals.h"
#include "../../../../../include/BSPackedAdditionalGeometryData.h"
#include "../../../../../include/NiAdditionalGeometryData.h"
#include "../../../../../include/NiRenderer.h"

// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

extern void* DAT_0109ded8;

struct NiAGDDataBlock
{
    void* m_pVtbl;
    unsigned int m_uiRef;
    unsigned int m_uiSize;
    unsigned char m_bFlag;
    unsigned char m_bFlag2;
};

// Allocates a 16-byte NiAGDDataBlock, initialises its fields to zero, sets its vtable, and returns it (or null on failure).
// @fnv 0x00a7f650
// pdb: BSPackedAdditionalGeometryData::CreateAGDDataBlock | BSPackedAdditionalGeometryData.obj | retail, vtable slot, high
NiAGDDataBlock* __cdecl CreateNiAGDDataBlock()
{
    NiAGDDataBlock* pDataBlock = (NiAGDDataBlock*)g_memoryManager.Allocate(0x10);
    if (pDataBlock != 0)
    {
        pDataBlock->m_uiRef = 0;
        pDataBlock->m_uiSize = 0;
        pDataBlock->m_bFlag = 0;
        *(void**)(void*)pDataBlock = (void*)&DAT_0109ded8;
        pDataBlock->m_bFlag2 = 0;
        return pDataBlock;
    }
    return 0;
}


struct NiAGDDataBlockFreeBuffer
{
    void __thiscall FreeBuffer(void* pvBuffer);
};

// If pvBuffer is null and m_bFlag is set, substitutes m_uiSize, then calls the renderer's vtable slot at offset 0x138 with the buffer.
// @fnv 0x00a7f5f0
void __thiscall NiAGDDataBlockFreeBuffer::FreeBuffer(void* pvBuffer)
{
    void* pVal = pvBuffer;
    if (pvBuffer == 0 && ((NiAGDDataBlock*)this)->m_bFlag != 0)
        pVal = (void*)((NiAGDDataBlock*)this)->m_uiSize;
    NiRenderer* pRenderer = NiRenderer::ms_pRenderer;
    void** pVt = (void**)*(void**)pRenderer;
    ((void(__thiscall*)(NiRenderer*, void*))pVt[0x138 / 4])(pRenderer, pVal);
}

// The shared block has no buffer methods yet. Explicit ECX and unused EDX
// parameters retain the original thiscall argument layout.
// If pvBuffer is null and unk0C is set, substitutes unk08/unk04; unless
// unk0D is set, calls the renderer slot at 0x130 with the buffer and size.
// @fnv 0x00a7f570
void __fastcall FreePackedAGDBuffer(BSPackedAdditionalGeometryData::NiBSPackedAGDDataBlock* pBlock,
                                  void*, void* pvBuffer, unsigned int uiBufferSize)
{
    if (!pvBuffer && pBlock->unk0C)
    {
        pvBuffer = pBlock->unk08;
        uiBufferSize = pBlock->unk04;
    }
    if (!pBlock->unk0D)
    {
        NiRenderer* pRenderer = NiRenderer::ms_pRenderer;
        void** pVt = *(void***)pRenderer;
        ((void(__thiscall*)(NiRenderer*, void*, unsigned int))pVt[0x130 / 4])(pRenderer, pvBuffer, uiBufferSize);
    }
}

// @fnv 0x00a7f5b0
void __fastcall ReleasePackedAGDBuffer(BSPackedAdditionalGeometryData::NiBSPackedAGDDataBlock* pBlock,
                                     void*, void* pvBuffer, unsigned int uiBufferSize)
{
    if (!pvBuffer && pBlock->unk0C)
    {
        pvBuffer = pBlock->unk08;
        uiBufferSize = pBlock->unk04;
    }
    if (!pBlock->unk0D)
    {
        NiRenderer* pRenderer = NiRenderer::ms_pRenderer;
        void** pVt = *(void***)pRenderer;
        ((void(__thiscall*)(NiRenderer*, void*, unsigned int))pVt[0x134 / 4])(pRenderer, pvBuffer, uiBufferSize);
    }
}

// @fnv 0x00a7f620
// pdb: BSPackedAdditionalGeometryData::IsEqual | BSPackedAdditionalGeometryData.obj | retail, vtable slot, high
// pdb params: pkObject
// pdb locals: pkData
bool __fastcall IsPackedAdditionalGeometryDataEqual(BSPackedAdditionalGeometryData* pData,
                                                   void*, const BSPackedAdditionalGeometryData* pkObject)
{
    if (pData->NiAdditionalGeometryData_IsEqual(pkObject) && pData->m_uiShaderDeclarationIndex == pkObject->m_uiShaderDeclarationIndex &&
        pData->m_uiUnknownValue == pkObject->m_uiUnknownValue)
        return true;
    return false;
}

// @fnv 0x00a7f560
void* __fastcall AllocatePackedAGDBuffer(BSPackedAdditionalGeometryData::NiBSPackedAGDDataBlock*,
                                       void*, unsigned int uiBufferSize)
{
    void* p = NiRenderer::ms_pRenderer;
    void** vtbl = *(void***)p;
    return ((void*(__thiscall*)(void*, unsigned int))vtbl[0x12c / 4])(p, uiBufferSize);
}
