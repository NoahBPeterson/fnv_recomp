#define FNV64_NITARRAY_INLINE_BODIES
// gamebryo2.2/corelibs/niconsolerenderer/nidynamicgeometrygroup.cpp: dynamic geometry groups and buffer helpers (17 functions)

#include "../../../../include/NiDynamicGeometryGroup.h"
#include "../../../../include/NiGeometryGroup.h"
#include "nidynamicgeometrygroup_decls.h"
#include "../../../../include/BSFadeNode.h"
#include "../../../../include/NiObject.h"
#include "../../../../include/BSShaderStage.h"
#include "../../../../include/MemoryManagerGlobals.h"
#include "../../../../include/NiGeometryBufferData.h"
#include "../../../../include/NiGeometryData.h"
#include "../../../../include/NiTriShapeData.h"
#include "../../../../include/NiTriStripsData.h"
#include "../../../../include/NiSkinPartition.h"
#include "../../../../include/NiScreenTexture.h"
#include "../../../../include/NiTMapBase.h"
#include "../../../../include/NiTPointerMap.h"
#include "../../../../include/NiTArray.h"
#include "../../../../include/NiTMallocInterface.h"
#include <d3d9.h>
#include <memory>
#include <new>

class NiSkinInstance;

typedef NiTArray<NiVBDynamicSet*, NiTMallocInterface<NiVBDynamicSet*> > DynamicSetArray;
typedef NiTArray<NiVBChip*, NiTMallocInterface<NiVBChip*> > DynamicChipArray;

// RTTI vftables 0x010f107c / 0x010f109c identify the sets/chips maps as
// NiTPointerMap<unsigned int, NiVBDynamicSet*> / NiTPointerMap<unsigned int, NiVBChip*>.
// Their bases at 0x010f103c / 0x010f105c use NiTPointerAllocator<unsigned int>.
#ifndef _WIN64
static_assert(sizeof(NiDynamicGeometryGroup) == 0x50);
static_assert(offsetof(NiDynamicGeometryGroup, m_kSets) == 0x0c);
static_assert(offsetof(NiDynamicGeometryGroup, m_kChips) == 0x1c);
static_assert(offsetof(NiDynamicGeometryGroup, m_kMultiStreamSets) == 0x2c);
static_assert(offsetof(NiDynamicGeometryGroup, m_kMultiStreamChips) == 0x3c);
static_assert(offsetof(NiDynamicGeometryGroup, m_uiNextIndex) == 0x4c);
#endif

// Constructs a NiDynamicGeometryGroup and initializes nextIndex to 0.
// @fnv 0x00e957b0
// pdb: NiDynamicGeometryGroup::NiDynamicGeometryGroup | NiDynamicGeometryGroup.obj | retail, upstream name already matches, high
NiDynamicGeometryGroup::NiDynamicGeometryGroup() : m_uiNextIndex(0)
{}

// @fnv 0x00e951e0
// src: XBOX_PDB 0x00e951e0
// pdb: NiDynamicGeometryGroup::ReleaseChip | NiDynamicGeometryGroup.obj | retail, upstream name already matches, high
// pdb params: pkBuffData, uiStream
// pdb locals: pkChip, pkSet
void NiDynamicGeometryGroup::ReleaseChip(NiGeometryBufferData* data, unsigned int stream)
{
    if (stream >= data->m_uiRegisterStreamCount || !data->m_ppkVertexBuffers)
        return;
    // 0x00a89af0 is just "ret 4": the dynamic set retains the VB and
    // group retains the chip, for reuse when the same key is requested.
    if (auto* chip = data->m_ppkVertexBuffers[stream])
    {
        chip->m_pkVB = nullptr;
        data->m_ppkVertexBuffers[stream] = nullptr;
    }
}


extern NiGeometryGroup* DAT_0126fa34;
extern void* DAT_010f1008;

// Returns the cached NiGeometryGroup singleton, constructing it with BSFadeNode::operator new and initialising it if DAT_0126fa34 is null.
// @fnv 0x00e94d70
// pdb: NiUnsharedGeometryGroup::Create | NiUnsharedGeometryGroup.obj | retail, call graph, medium
NiGeometryGroup* __cdecl GetGeometryGroup()
{
    NiGeometryGroup* pkGroup = DAT_0126fa34;
    if (pkGroup == 0)
    {
        pkGroup = static_cast<NiGeometryGroup*>(BSFadeNode::operator new(0xc));
        if (pkGroup != 0)
        {
            pkGroup->NiGeometryGroup::NiGeometryGroup();
            *reinterpret_cast<void**>(pkGroup) = &DAT_010f1008;
            DAT_0126fa34 = pkGroup;
        }
        else
        {
            DAT_0126fa34 = 0;
        }
    }
    return DAT_0126fa34;
}

// @fnv 0x00e95780
void* __fastcall DestroySetArray(DynamicSetArray* array, void*, unsigned int auiFlags)
{
    array->~DynamicSetArray();
    if (auiFlags & 1)
        g_memoryManager.Deallocate(array);
    return array;
}

// Destroys the group, frees it when bit 0 of uiFlags is set, and returns its address.
// @fnv 0x00e95b40
void* __fastcall DestroyIfFlagged(NiDynamicGeometryGroup* group, void*, unsigned int uiFlags)
{
    group->NiDynamicGeometryGroup::~NiDynamicGeometryGroup();
    if (uiFlags & 1)
        NiMemObject::operator delete(group, sizeof(*group));
    return group;
}

// @fnv 0x00e95380
void* __fastcall DestroyChipMap(NiTPointerMap<unsigned int, NiVBChip*>* map, void*, unsigned int uiFlags)
{
    map->~NiTPointerMap();
    if (uiFlags & 1)
        g_memoryManager.Deallocate(map);
    return map;
}

// Clears a slot and updates the array's logical size and occupied count.
// @fnv 0x00a93c50
// pdb: NiBSPNode::SaveBinary | NiBSPNode.obj | debug, object-file run extension, low
// pdb params: stream
template <class T, class TAlloc>
inline T NiTArray<T, TAlloc>::RemoveAt(unsigned int uiIndex)
{
    if (uiIndex >= m_usSize)
        return 0;

    T element = m_pBase[uiIndex];
    m_pBase[uiIndex] = 0;
    if (element)
        m_usESize--;

    if (uiIndex == (unsigned short)(m_usSize - 1))
        m_usSize--;

    return element;
}

template NiVBDynamicSet* DynamicSetArray::RemoveAt(unsigned int);

// @fnv 0x00e95300
void* __fastcall DestroySetMap(NiTPointerMap<unsigned int, NiVBDynamicSet*>* map, void*, unsigned int uiFlags)
{
    map->~NiTPointerMap();
    if (uiFlags & 1)
        g_memoryManager.Deallocate(map);
    return map;
}

namespace fnv_00e95500 {
// Creates and registers renderer data for a screen texture on first use.
// @fnv 0x00e95500
void __fastcall EnsureBuffer(NiDynamicGeometryGroup* group, void*, NiScreenTexture* destination)
{
    if (destination->m_pkBuffData)
        return;

    void* storage = g_memoryManager.Allocate(sizeof(NiGeometryBufferData));
    auto* newBuffer = storage ? ::new (storage) NiGeometryBufferData : nullptr;
    newBuffer->m_eRequestType = 4;
    destination->m_pkBuffData = newBuffer;
    newBuffer->m_uiValue1 = 0x01400000u;
    group->AddObject(newBuffer);
    destination->m_usDirtyFlags = 0xffff;
}
}  // namespace fnv_00e95500

// @fnv 0x00e953c0
void __fastcall CreateBufferData(NiDynamicGeometryGroup* group, void*, NiGeometryData* pkData,
                                    NiSkinInstance*, NiSkinPartition::Partition* pkPartition)
{
    auto& slot = pkPartition ? pkPartition->m_pkBuffData : pkData->m_pkBuffData;
    if (slot)
        return;

    void* storage = g_memoryManager.Allocate(sizeof(NiGeometryBufferData));
    auto* pkBuffData = storage ? ::new (storage) NiGeometryBufferData : nullptr;

    if (pkPartition)
        pkBuffData->m_eRequestType = pkPartition->m_usStrips ? 5u : 4u;
    else if (pkData->IsKindOfType(&NiTriShapeData::ms_kRTTI))
        pkBuffData->m_eRequestType = 4;
    else if (pkData->IsKindOfType(&NiTriStripsData::ms_kRTTI))
        pkBuffData->m_eRequestType = 5;
    slot = pkBuffData;

    unsigned int textureSets = pkData->m_usDataFlags & NiGeometryData::TEXTURE_SET_MASK;
    if (textureSets > BSStageState::maxBlendStages)
        textureSets = BSStageState::maxBlendStages;
    unsigned int flags = textureSets << 24;
    if (pkData->m_pkColor)
        flags |= 0x400000;
    if (pkData->m_pkNormal)
    {
        flags |= 0x800000;
        if (pkData->m_usDataFlags & NiGeometryData::NBT_METHOD_MASK)
            flags |= 0x200000;
    }

    pkBuffData->m_uiValue1 = flags;
    group->AddObject(pkBuffData);
    pkData->SetDirtyFlags(0xffffu);
}

class NiVBDynamicSet : public NiMemObject
{
public:
    unsigned int index = 0;
    unsigned int fvf = 0;
    unsigned int capacity = 0;
    IDirect3DDevice9* device = nullptr;
    IDirect3DVertexBuffer9* buffer = nullptr;
    unsigned int offset = 0;

    ~NiVBDynamicSet()
    {
        if (buffer)
            buffer->Release();
        if (device)
            device->Release();
    }

    IDirect3DVertexBuffer9* AllocateStream(unsigned int bytes, unsigned int* start,
        unsigned int* lockFlags, bool forceDiscard, bool software);
};

#ifndef _WIN64
static_assert(sizeof(NiVBDynamicSet) == 0x18);
static_assert(offsetof(NiVBDynamicSet, device) == 0xc);
static_assert(offsetof(NiVBDynamicSet, buffer) == 0x10);
static_assert(offsetof(NiVBDynamicSet, offset) == 0x14);
#endif

NiVBDynamicSet* __cdecl CreateBufferSetData(unsigned int size, void* device, unsigned int fvf, unsigned int index);

// @fnv 0x00e95550
NiVBChip* NiDynamicGeometryGroup::CreateChip(NiGeometryBufferData* data, unsigned int stream)
{
    const unsigned int count = data->m_uiRegisterStreamCount;
    if (stream >= count || !data->m_puiVertexStrides)
        return nullptr;
    const unsigned int stride = data->m_puiVertexStrides[stream];
    if (!stride || data->m_uiVertexDataSize > ~0u / stride)
        return nullptr;

    const unsigned int bytes = data->m_uiVertexDataSize * stride;
    const unsigned int fvf = data->m_uiGroupIndex;
    const unsigned int key = fvf ? fvf : (stride | 0x80000000u);
    NiVBDynamicSet* set = nullptr;
    const bool multi = count > 1;
    if (multi)
    {
        if (count > 0xffffu)
            return nullptr;
        // A failed second allocation leaves the first array grown. Retry
        // each independently before indexing either array.
        if (m_kMultiStreamSets.m_usMaxSize < count)
            m_kMultiStreamSets.SetSize(count);
        if (m_kMultiStreamChips.m_usMaxSize < m_kMultiStreamSets.m_usMaxSize)
            m_kMultiStreamChips.SetSize(m_kMultiStreamSets.m_usMaxSize);
        if (m_uiNextIndex >= m_kMultiStreamSets.m_usMaxSize)
            m_uiNextIndex = 0;
        set = m_kMultiStreamSets.m_pBase[m_uiNextIndex];
    }
    else
    {
        m_kSets.GetAt(key, set);
    }
    if (!set)
    {
        std::unique_ptr<NiVBDynamicSet> created(
            CreateBufferSetData(2048, m_pkD3DDevice, multi ? 0 : fvf, 0));
        if (multi)
            m_kMultiStreamSets.SetAt(m_uiNextIndex, created.get());
        else
            m_kSets.SetAt(key, created.get());
        set = created.release();
    }
    unsigned int start = 0;
    unsigned int flags = 0;
    auto* buffer = set->AllocateStream(bytes, &start, &flags, multi, data->m_bIsInitialized);
    if (!buffer)
        return nullptr;
    NiVBChip* chip = nullptr;
    if (multi)
        chip = m_kMultiStreamChips.m_pBase[m_uiNextIndex];
    else
        m_kChips.GetAt(key, chip);
    if (!chip)
    {
        // 0x00537d60 starts from a zeroed chip with no block or neighbours.
        std::unique_ptr<NiVBChip> created(new NiVBChip);
        if (multi)
            m_kMultiStreamChips.SetAt(m_uiNextIndex, created.get());
        else
            m_kChips.SetAt(key, created.get());
        chip = created.release();
    }
    chip->m_pkVB = buffer;
    chip->m_uiOffset = start;
    chip->m_uiSize = bytes;
    chip->m_pkDynamicSet = set;
    chip->m_uiLockFlags = flags;
    data->m_uiBufferSize = multi ? 0 : start / stride;
    if (multi)
        ++m_uiNextIndex;
    return chip;
}

extern NiGeometryGroup* DAT_0126fa38;

// Creates the NiDynamicGeometryGroup singleton on first use and returns it.
// @fnv 0x00e95b10
// src: XBOX_RETAIL_PDB 0x00e95b10
// pdb: NiDynamicGeometryGroup::Create | NiDynamicGeometryGroup.obj | retail, call graph, high
NiGeometryGroup* __cdecl NiDynamicGeometryGroup_Create() throw()
{
    try
    {
        if (!DAT_0126fa38)
            DAT_0126fa38 = new NiDynamicGeometryGroup;
        return DAT_0126fa38;
    }
    catch (const std::bad_alloc&)
    {
        return nullptr;
    }
}

// @fnv 0x00e95230
// pdb: NiVBDynamicSet::Create | NiDynamicGeometryGroup.obj | retail, object-file run extension, low
// pdb params: uiBlockSize, pkD3DDevice, uiFVF, uiIndex
// pdb locals: pkSet
NiVBDynamicSet* __cdecl CreateBufferSetData(unsigned int size, void* device, unsigned int fvf, unsigned int index)
{
    auto* set = new NiVBDynamicSet;
    if (set)
    {
        set->capacity = (size & 15u) ? (size & ~15u) + 32u : size;
        set->device = static_cast<IDirect3DDevice9*>(device);
        if (set->device)
            set->device->AddRef();
        set->fvf = fvf;
        set->index = index;
    }
    return set;
}

// Scalar deleting destructor entry points retain the original member ABI.
// @fnv 0x00e952c0
void* __fastcall DestroySetMapBase(NiTMapBase<NiTPointerAllocator<unsigned int>, unsigned int, NiVBDynamicSet*>* map,
                                 void*, unsigned int uiFlags)
{
    map->NiTMapBase::~NiTMapBase();
    if (uiFlags & 1)
        g_memoryManager.Deallocate(map);
    return map;
}

// @fnv 0x00e95340
void* __fastcall DestroyChipMapBase(NiTMapBase<NiTPointerAllocator<unsigned int>, unsigned int, NiVBChip*>* map,
                                  void*, unsigned int uiFlags)
{
    map->NiTMapBase::~NiTMapBase();
    if (uiFlags & 1)
        g_memoryManager.Deallocate(map);
    return map;
}

// Updates the stream size and allocation as needed, advances or resets the offset, sets flags, and returns the stream pointer.
// @fnv 0x00e987c0
IDirect3DVertexBuffer9* NiVBDynamicSet::AllocateStream(unsigned int bytes, unsigned int* start,
    unsigned int* lockFlags, bool forceDiscard, bool software)
{
    if (capacity < bytes)
    {
        if (bytes > ~0u - 31u)
            return nullptr;
        if (buffer)
            buffer->Release();
        buffer = nullptr;
        // PC deliberately leaves one extra 16-byte block for unaligned sizes.
        capacity = (bytes & 15u) ? (bytes & ~15u) + 32u : bytes;
    }

    if (!buffer)
    {
        const unsigned int usage = D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY
            | (software ? D3DUSAGE_SOFTWAREPROCESSING : 0u);
        if (!device || FAILED(device->CreateVertexBuffer(capacity, usage, fvf, D3DPOOL_DEFAULT,
                                                         &buffer, nullptr)) || !buffer)
            return nullptr;
        offset = 0;
    }
    if (forceDiscard || bytes > capacity - offset)
        offset = 0;
    *start = offset;
    *lockFlags = offset ? D3DLOCK_NOOVERWRITE : D3DLOCK_DISCARD;
    offset += bytes;
    return buffer;
}

// The group owns its sets and chips. The member destructors return the
// map nodes and release their bucket tables and primitive arrays.
// @fnv 0x00e95880
// src: XBOX_RETAIL_PDB 0x00e95880
// pdb: NiDynamicGeometryGroup::~NiDynamicGeometryGroup | NiDynamicGeometryGroup.obj | retail, object-file gap fill, high
// pdb locals: kPos, pkSet, uiIndex, pkChip, i
NiDynamicGeometryGroup::~NiDynamicGeometryGroup()
{
    unsigned key;
    NiVBDynamicSet* set;
    NiVBChip* chip;
    auto* setPos = m_kSets.GetFirstPos();
    while (setPos)
    {
        m_kSets.GetNext(setPos, key, set);
        m_kSets.RemoveAt(key);
        delete set;
    }
    auto* chipPos = m_kChips.GetFirstPos();
    while (chipPos)
    {
        m_kChips.GetNext(chipPos, key, chip);
        m_kChips.RemoveAt(key);
        delete chip;
    }
    for (unsigned int i = 0; i < m_kMultiStreamSets.m_usMaxSize; ++i)
    {
        delete m_kMultiStreamSets.RemoveAt(i);
        delete m_kMultiStreamChips.RemoveAt(i);
    }
    if (this == DAT_0126fa38)
        DAT_0126fa38 = nullptr;
}
