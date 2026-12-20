#include "nishaderregisterstream.h"
#include "nigeometrybufferdata.h"
#include "../../../../include/MemoryManager.h"
#include "../../../../include/NiDX9Renderer.h"
#include "../../../../include/NiDX9VertexBufferManager.h"
#include "../../../../include/NiGeometryBufferData.h"
#include "../../../../include/NiGeometryGroup.h"
#include "../../../../include/NiRTTI.h"
#include <d3d9.h>
#include <limits.h>
#include <new>

extern MemoryManager g_memoryManager;

#if !defined(_WIN64)
static_assert(sizeof(NiShaderDeclaration) == 8);
static_assert(sizeof(NiD3DShaderDeclaration) == 0x2c);
static_assert(sizeof(NiDX9ShaderDeclaration) == 0x38);
static_assert(offsetof(NiDX9ShaderDeclaration, m_pkElements) == 0x2c);
static_assert(offsetof(NiDX9ShaderDeclaration, m_hVertexDecl) == 0x30);
static_assert(offsetof(NiDX9ShaderDeclaration, m_bSoftwareVertexProcessing) == 0x34);
static_assert(sizeof(NiD3DShaderRegisterEntry) == 0x1c);
static_assert(offsetof(NiD3DShaderRegisterEntry, input) == 8);
static_assert(offsetof(NiD3DShaderRegisterEntry, usageIndex) == 0x18);
static_assert(sizeof(NiD3DShaderDeclaration__ShaderRegisterStream) == 0x10);
static_assert(offsetof(NiD3DShaderDeclaration__ShaderRegisterStream, entries) == 8);
#endif

// @fnv 0x00fc79b0
const NiRTTI NiShaderDeclaration::ms_RTTI("NiShaderDeclaration", &NiObject::ms_RTTI);

// PC 0x00e7a760 writes these exact sizes. Share the table with the vertex
// conversion routines even when only the declaration library is loaded.
unsigned int DAT_0126f508[NiShaderDeclaration::SPTYPE_NONE] = {
    4, 8, 12, 16, 4, 4, 4, 8, 4, 4, 8, 4, 8, 4, 4, 4, 8
};

// @fnv 0x00e78840
NiD3DShaderDeclaration::NiD3DShaderDeclaration()
    : m_pkRenderer(nullptr), m_pkVBManager(nullptr), m_pkD3DDevice(nullptr),
      m_uiDeclSize(0), m_uiCurrDeclIndex(0), m_uiMaxStreamEntryCount(0),
      m_uiStreamCount(0), m_pkStreamEntries(nullptr), m_bModified(false)
{
}

// @fnv 0x00e78be0
NiD3DShaderDeclaration::~NiD3DShaderDeclaration()
{
    if (m_pkStreamEntries)
    {
        for (unsigned int i = 0; i < m_uiStreamCount; ++i)
            delete[] m_pkStreamEntries[i].entries;
        delete[] m_pkStreamEntries;
    }
    if (m_pkD3DDevice)
        m_pkD3DDevice->Release();
}

// @fnv 0x00e78510
NiDX9ShaderDeclaration::~NiDX9ShaderDeclaration()
{
    g_memoryManager.Deallocate(m_pkElements);
    if (m_hVertexDecl)
        m_hVertexDecl->Release();
}

// @fnv 0x00e76700
NiDX9ShaderDeclaration* NiDX9ShaderDeclaration::Create(NiRenderer* renderer,
    unsigned int maxEntries, unsigned int streamCount)
{
    auto* dx9 = static_cast<NiDX9Renderer*>(renderer);
    if (!dx9 || !dx9->pD3DDevice || streamCount > dx9->GetMaxStreams())
        return nullptr;

    NiDX9ShaderDeclaration* declaration = nullptr;
    try
    {
        declaration = new NiDX9ShaderDeclaration;
        if (declaration->Initialize(dx9, maxEntries, streamCount))
            return declaration;
    }
    catch (const std::bad_alloc&)
    {
        // NiMemObject now throws on allocation failure. Each constructed
        // stream starts with a null entry array, so partial teardown is safe.
    }
    delete declaration;
    return nullptr;
}

// @fnv 0x00e78c60
bool NiD3DShaderDeclaration::Initialize(NiDX9Renderer* renderer, unsigned int maxEntries,
                                        unsigned int streamCount)
{
    m_pkRenderer = renderer;
    m_pkVBManager = renderer->GetVertexBufferManager();
    m_pkD3DDevice = renderer->pD3DDevice;
    m_pkD3DDevice->AddRef();
    m_uiMaxStreamEntryCount = maxEntries;
    m_uiStreamCount = streamCount;
    m_pkStreamEntries = new NiD3DShaderDeclaration__ShaderRegisterStream[streamCount];
    for (unsigned int i = 0; i < streamCount; ++i)
        m_pkStreamEntries[i].entries = new NiD3DShaderRegisterEntry[maxEntries];
    return true;
}

void NiDX9ShaderDeclaration::Invalidate()
{
    m_bModified = true;
    if (m_hVertexDecl)
    {
        m_hVertexDecl->Release();
        m_hVertexDecl = nullptr;
    }
}

// @fnv 0x00e76450
bool NiDX9ShaderDeclaration::SetEntryAlt(unsigned int stream, unsigned int index, unsigned int,
    ShaderParameter input, ShaderParameterType type, ShaderParameterUsage usage,
    unsigned int usageIndex, ShaderParameterTesselator tessellator)
{
    if (index >= m_uiMaxStreamEntryCount || stream >= m_uiStreamCount ||
        static_cast<unsigned int>(type) >= SPTYPE_COUNT ||
        static_cast<unsigned int>(usage) >= SPUSAGE_COUNT ||
        static_cast<unsigned int>(tessellator) >= SPTESS_COUNT)
        return false;
    auto& entry = m_pkStreamEntries[stream].entries[index];
    if (entry.input != input || entry.type != type || entry.usage != usage ||
        entry.usageIndex != usageIndex || entry.tessellator != tessellator)
    {
        entry.input = input;
        entry.type = (input == SHADERPARAM_NI_BLENDWEIGHT && type != SPTYPE_FLOAT16_4) ?
            SPTYPE_FLOAT3 : type;
        entry.usage = usage;
        entry.usageIndex = usageIndex;
        entry.tessellator = tessellator;
        Invalidate();
    }
    return true;
}

// @fnv 0x00e76500
bool NiDX9ShaderDeclaration::RemoveEntry(unsigned int index, unsigned int stream)
{
    if (index >= m_uiMaxStreamEntryCount || stream >= m_uiStreamCount)
        return false;
    auto& entry = m_pkStreamEntries[stream].entries[index];
    entry.input = SHADERPARAM_INVALID;
    entry.type = SPTYPE_NONE;
    Invalidate();
    return true;
}

// @fnv 0x00e76570
bool NiDX9ShaderDeclaration::ClearAllEntries(unsigned int stream)
{
    if (stream >= m_uiStreamCount)
        return false;
    auto* entries = m_pkStreamEntries[stream].entries;
    for (unsigned int i = 0; i < m_uiMaxStreamEntryCount; ++i)
    {
        entries[i].input = SHADERPARAM_INVALID;
        entries[i].type = SPTYPE_NONE;
    }
    Invalidate();
    return true;
}

// @fnv 0x00e76660
unsigned int NiDX9ShaderDeclaration::AddEntry(const NiD3DShaderRegisterEntry& entry,
                                              unsigned short stream)
{
    // PC type, method and usage tables 0x011bee68/0x011beeb0/0x011beecc
    // map every active Gamebryo enum to the identically numbered D3D9 value.
    auto& element = m_pkElements[m_uiCurrDeclIndex++];
    element.Stream = stream;
    element.Offset = static_cast<WORD>(entry.offset);
    element.Type = static_cast<BYTE>(entry.type);
    element.Method = static_cast<BYTE>(entry.tessellator);
    element.Usage = static_cast<BYTE>(entry.usage);
    element.UsageIndex = static_cast<BYTE>(entry.usageIndex);
    return DAT_0126f508[entry.type];
}

// @fnv 0x00e76a80
IDirect3DVertexDeclaration9* NiDX9ShaderDeclaration::GetD3DDeclaration()
{
    if (!m_bModified)
        return m_hVertexDecl;
    Invalidate();

    unsigned int count = 0;
    for (unsigned int i = 0; i < m_uiStreamCount; ++i)
    {
        auto& stream = m_pkStreamEntries[i];
        stream.active = false;
        for (unsigned int j = 0; j < m_uiMaxStreamEntryCount; ++j)
        {
            if (stream.entries[j].Active())
            {
                if (count == UINT_MAX / sizeof(*m_pkElements) - 1)
                    return nullptr;
                ++count;
                stream.active = true;
            }
        }
    }
    if (!count)
    {
        m_uiDeclSize = 0;
        return nullptr;
    }
    ++count; // D3DDECL_END
    if (m_uiDeclSize < count)
    {
        g_memoryManager.Deallocate(m_pkElements);
        m_pkElements = nullptr;
    }
    if (!m_pkElements)
    {
        m_pkElements = static_cast<D3DVERTEXELEMENT9*>(
            g_memoryManager.Allocate(static_cast<unsigned int>(count * sizeof(*m_pkElements))));
        if (!m_pkElements)
            return nullptr;
        m_uiDeclSize = count;
    }

    m_uiCurrDeclIndex = 0;
    for (unsigned int i = 0; i < m_uiStreamCount; ++i)
    {
        auto& stream = m_pkStreamEntries[i];
        if (!stream.active)
            continue;
        unsigned int offset = 0;
        for (unsigned int j = 0; j < m_uiMaxStreamEntryCount; ++j)
        {
            auto& entry = stream.entries[j];
            if (entry.Active())
            {
                entry.offset = offset;
                offset += AddEntry(entry, static_cast<unsigned short>(i));
            }
        }
        stream.stride = offset;
    }

    m_pkElements[m_uiCurrDeclIndex] = D3DDECL_END();
    if (FAILED(m_pkD3DDevice->CreateVertexDeclaration(m_pkElements, &m_hVertexDecl)))
        return nullptr;
    m_bModified = false;
    return m_hVertexDecl;
}

void __fastcall SetVertexDeclaration(NiGeometryBufferData*, int, COMUnknownInterface*);
bool __stdcall NiDX9VertexBufferManager_AllocateBufferSpace(NiGeometryBufferData*, unsigned int);
struct SkinProcessor767 { void NiSkinInstance_Deform(void*,void*,unsigned,char*,char*,char*,char*,unsigned); };

#if !defined(_WIN64)
static_assert(offsetof(NiGeometryBufferData, m_bIsInitialized) == 0x14);
static_assert(offsetof(NiGeometryBufferData, m_uiRegisterStreamCount) == 0x20);
static_assert(offsetof(NiGeometryBufferData, m_puiVertexStrides) == 0x24);
static_assert(offsetof(NiGeometryBufferData, m_ppkVertexBuffers) == 0x28);
static_assert(offsetof(NiGeometryData, m_pkBuffData) == 0x34);
static_assert(offsetof(NiSkinPartition::Partition, m_usVertices) == 0x1c);
static_assert(offsetof(NiSkinPartition::Partition, m_pkBuffData) == 0x28);
#endif

// @fnv 0x00e76770
NiVBChip* NiDX9ShaderDeclaration::CreateVertexBufferChip(NiGeometryData* geometry, NiSkinInstance* instance,
    NiSkinPartition::Partition* partition, unsigned int mask, NiVBChip* oldBuffer, unsigned int stream,
    char* destination, bool flag, unsigned int extra)
{
    const unsigned short count = partition ? partition->m_usVertices : geometry->GetActiveVertexCount();
    if (!count)
        return oldBuffer;

    IDirect3DVertexDeclaration9* declaration = nullptr;
    unsigned int streamCount = 0;
    if (!GenerateVertexParameters(&declaration, &streamCount) || stream >= streamCount)
        return nullptr;

    auto* data = static_cast<NiGeometryBufferData*>(partition ? partition->m_pkBuffData : geometry->m_pkBuffData);
    if (!data)
        return nullptr;
    SetVertexDeclaration(data, 0, reinterpret_cast<COMUnknownInterface*>(declaration));
    const auto& row = m_pkStreamEntries[stream];
    if (stream < data->m_uiRegisterStreamCount)
        data->m_puiVertexStrides[stream] = row.stride;
    if (m_pkRenderer->UsesSoftwareVertexProcessing())
        data->m_bIsInitialized = GetSoftwareVertexProcessing();

    NiVBChip* chip = oldBuffer;
    IDirect3DVertexBuffer9* locked = nullptr;
    if (!destination)
    {
        if (!m_pkVBManager || !row.stride || row.stride > UINT_MAX / count)
            return nullptr;
        D3DVERTEXBUFFER_DESC desc{};
        if (!chip || !chip->m_pkVB || FAILED(chip->m_pkVB->GetDesc(&desc)) || desc.Format != D3DFMT_VERTEXDATA ||
            desc.Size < GetVertexStride(stream) * count)
        {
            if (stream >= data->m_uiRegisterStreamCount || !data->m_ppkVertexBuffers ||
                !data->m_pkOwnerGroup || !NiDX9VertexBufferManager_AllocateBufferSpace(data, stream))
                return nullptr;
            chip = data->m_ppkVertexBuffers[stream];
            mask = 0xfff;
        }
        if (!chip || !chip->m_pkVB || chip->m_uiSize < row.stride * count)
            return nullptr;
        locked = chip->m_pkVB;
        destination = m_pkVBManager->LockVB(locked, chip->m_uiOffset, chip->m_uiSize, chip->m_uiLockFlags);
        if (!destination)
            return nullptr;
    }

    E7Skin skin{};
    if (partition)
    {
        skin.weights = partition->m_pfWeights;
        skin.indices = partition->m_pusVertexMap;
        skin.packed = partition->m_pucBonePalette;
        skin.components = partition->m_usBonesPerVertex;
    }

    const bool deform = instance && !partition;
    char* position = nullptr;
    char* normal = nullptr;
    char* binormal = nullptr;
    char* tangent = nullptr;
    for (unsigned int i = 0; i < m_uiMaxStreamEntryCount; ++i)
    {
        const auto& entry = row.entries[i];
        if (!entry.Active())
            continue;
        char* output = destination + entry.offset;
        switch (entry.input)
        {
        case SHADERPARAM_NI_POSITION:
            if (!(mask & 1)) continue;
            if (deform) { position = output; continue; }
            break;
        case SHADERPARAM_NI_NORMAL:
            if (!(mask & 2)) continue;
            if (deform) { normal = output; continue; }
            break;
        case SHADERPARAM_NI_BINORMAL:
            if (!(mask & 2)) continue;
            if (deform) { binormal = output; continue; }
            break;
        case SHADERPARAM_NI_TANGENT:
            if (!(mask & 2)) continue;
            if (deform) { tangent = output; continue; }
            break;
        case SHADERPARAM_NI_COLOR:
            if (!(mask & 4)) continue;
            break;
        default:
            if (entry.input >= SHADERPARAM_NI_TEXCOORD0 && entry.input <= SHADERPARAM_NI_TEXCOORD7 &&
                !(mask & 8))
                continue;
        }
        E7Descriptor descriptor{entry.reserved, entry.offset,
                                static_cast<int>(entry.input), static_cast<unsigned int>(entry.type)};
        // Parameter 3 is unused by 0x00e7a200. Skinning is a separate call below.
        ConvertGeometryData(count, geometry, 0, partition ? &skin : nullptr, &descriptor,
                            row.stride, output, flag, extra);
    }
    if (deform)
        reinterpret_cast<SkinProcessor767*>(instance)->NiSkinInstance_Deform(geometry->m_pkVertex,
            geometry->m_pkNormal, geometry->m_usVertices, position, normal, binormal, tangent, row.stride);
    if (locked && !m_pkVBManager->UnlockVB(locked))
        return nullptr;
    return chip;
}
