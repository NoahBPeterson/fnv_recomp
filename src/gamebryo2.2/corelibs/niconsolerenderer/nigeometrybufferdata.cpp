// Gamebryo renderer data shared by the geometry groups.
#include <cstddef>
#include <cstring>
#include "nigeometrybufferdata.h"
#include "../../../../include/NiGeometryBufferData.h"
#include "../../../../include/NiGeometryGroup.h"
#include "../../../../include/MemoryManagerGlobals.h"
#include "../../../../include/NiLayoutCheck.h"
#include "fnv_native_allocator.h"

FNV_NI_LAYOUT_CHECK(NiGeometryBufferData_owner, offsetof(NiGeometryBufferData, m_pkOwnerGroup), 0x08, 0x10);
FNV_NI_LAYOUT_CHECK(NiGeometryBufferData_count, offsetof(NiGeometryBufferData, m_uiRegisterStreamCount), 0x20, 0x34);
FNV_NI_LAYOUT_CHECK(NiGeometryBufferData_strides, offsetof(NiGeometryBufferData, m_puiVertexStrides), 0x24, 0x38);
FNV_NI_LAYOUT_CHECK(NiGeometryBufferData_buffers, offsetof(NiGeometryBufferData, m_ppkVertexBuffers), 0x28, 0x40);
FNV_NI_LAYOUT_CHECK(NiGeometryBufferData_size, sizeof(NiGeometryBufferData), 0x54, 0x80);

// @fnv 0x00e947c0
// pdb: NiGeometryBufferData::NiGeometryBufferData | NiDynamicGeometryGroup.obj | debug, upstream name already matches, high
NiGeometryBufferData::NiGeometryBufferData()
{
    m_uiValue1 = 0;
    m_pkOwnerGroup = 0;
    m_uiGroupIndex = 0;
    m_pkVertexDeclaration = 0;
    m_bIsInitialized = false;
    m_uiVertexCount = 0;
    m_uiVertexDataSize = 0;
    m_uiRegisterStreamCount = 0;
    m_puiVertexStrides = 0;
    m_ppkVertexBuffers = 0;
    m_uiStartIndex = 0;
    m_uiPrimitiveCount = 0;
    m_pkIndexBuffer = 0;
    m_uiBufferSize = 0;
    m_eRequestType = 4;
    m_uiIndexArrayCount = 0;
    m_uiMinimumIndex = 0;
    m_uiMaximumIndex = 0;
    m_pusIndexData = 0;
    m_pusIndexArray = 0;
}

// @fnv 0x00e8eee0
void NiGeometryBufferData::ReleaseBuffers()
{
    if (m_pkIndexBuffer)
    {
        m_pkIndexBuffer->Release();
        m_pkIndexBuffer = NULL;
    }

    m_uiPrimitiveCount = 0;
}

// The renderer base has no owned fields (deleting entry 0x00e8ee80).
NiGeometryData::RendererData::~RendererData() = default;

// @fnv 0x00e8f0f0 (scalar deleting entry 0x00e8f170)
NiGeometryBufferData::~NiGeometryBufferData()
{
    if (m_pkOwnerGroup)
        for (unsigned int i = 0; i < m_uiRegisterStreamCount; ++i)
            m_pkOwnerGroup->ReleaseChip(this, i);
    ReleaseBuffers();
    _NiFree_00aa10f0(m_ppkVertexBuffers);
    _NiFree_00aa10f0(m_puiVertexStrides);
    if (m_pkVertexDeclaration)
        m_pkVertexDeclaration->Release();
}

// @fnv 0x00e8f010
void __fastcall SetGeometryGroupIndex(NiGeometryBufferData* apData, int, int aiIndex)
{
    apData->m_uiGroupIndex = aiIndex;
    if (apData->m_pkVertexDeclaration)
    {
        apData->m_pkVertexDeclaration->Release();
        apData->m_pkVertexDeclaration = 0;
    }
}

// Releases the old declaration, stores apDeclaration and AddRefs it when different,
// then resets the group index.
// @fnv 0x00e8f040
// pdb: D3DDevice::SetVertexDeclaration | NiXenonRenderer.obj | debug, upstream name already matches, high
// pdb params: pDecl
void __fastcall SetVertexDeclaration(NiGeometryBufferData* apData, int, COMUnknownInterface* apDeclaration)
{
    if (apDeclaration != apData->m_pkVertexDeclaration)
    {
        if (apData->m_pkVertexDeclaration)
            apData->m_pkVertexDeclaration->Release();
        apData->m_pkVertexDeclaration = apDeclaration;
        if (apDeclaration)
            apDeclaration->AddRef();
    }
    apData->m_uiGroupIndex = 0;
}

// @fnv 0x00e8ef10
void NiGeometryBufferData::SetStreamCount(unsigned int count)
{
    if (count == m_uiRegisterStreamCount)
        return;

    auto** buffers = static_cast<NiVBChip**>(_NiMalloc_00aa1070(count * sizeof(NiVBChip*)));
    auto* strides = static_cast<unsigned int*>(_NiMalloc_00aa1070(count * sizeof(unsigned int)));
    const unsigned int kept = count < m_uiRegisterStreamCount ? count : m_uiRegisterStreamCount;
    if (kept)
    {
        std::memcpy(buffers, m_ppkVertexBuffers, kept * sizeof(*buffers));
        std::memcpy(strides, m_puiVertexStrides, kept * sizeof(*strides));
    }
    if (count < m_uiRegisterStreamCount)
    {
        // ReleaseChip reads the old arrays. Keep them installed until all callbacks return.
        if (m_pkOwnerGroup)
            for (unsigned int i = count; i < m_uiRegisterStreamCount; ++i)
                m_pkOwnerGroup->ReleaseChip(this, i);
    }
    else
    {
        std::memset(buffers + kept, 0, (count - kept) * sizeof(*buffers));
        std::memset(strides + kept, 0, (count - kept) * sizeof(*strides));
    }
    g_memoryManager.Deallocate(m_ppkVertexBuffers);
    _NiFree_00aa10f0(m_puiVertexStrides);
    m_ppkVertexBuffers = buffers;
    m_puiVertexStrides = strides;
    m_uiRegisterStreamCount = count;
}

// Returns whether a geometry buffer data kind is enabled by checking bit fields in m_uiValue1.
// @fnv 0x00e8f080
// pdb: D3DDevice::Resolve | NiXenonRenderer.obj | debug, object-file run extension, low
// pdb params: Flags, pSourceRect, pDestTexture, pDestPoint, DestLevel, DestSliceOrFace, pClearColor, ClearZ, ClearStencil, pParameters
bool NiGeometryBufferData::IsKindEnabled(int kind)
{
    bool r;
    switch (kind)
    {
    case 4:
        r = ((m_uiValue1 >> 22) & 1) != 0;
        return r;
    case 3:
        r = ((m_uiValue1 >> 23) & 1) != 0;
        return r;
    case 13:
    case 14:
        r = ((m_uiValue1 >> 21) & 1) != 0;
        return r;
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
        return (unsigned int)(kind - 5) < (m_uiValue1 >> 24);
    }
    return false;
}
