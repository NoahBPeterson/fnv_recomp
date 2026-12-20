// Gamebryo NiSkinData: the legacy partition, bind poses and optional CPU weights.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiStream.h"
#include "NiSkinData.h"
#include "NiSkinBoneData.h"
#include "NiBound.h"
#include "NiRTTI.h"
#include "NiMessageCallback.h"
#include "NiLayoutCheck.h"
#include "MemoryManagerGlobals.h"
#include "fnv_native_stream_bytes.h"
#include <cstdio>
#include <cstring>
#include <new>
#include <type_traits>

FNV_NI_LAYOUT_CHECK(SkinData_size, sizeof(NiSkinData), 0x48, 0x60);
FNV_NI_LAYOUT_CHECK(SkinData_partition, offsetof(NiSkinData, m_sp), 0x08, 0x10);
FNV_NI_LAYOUT_CHECK(SkinData_transform, offsetof(NiSkinData, m_kSkinTransform), 0x0c, 0x18);

const NiRTTI NiSkinData::ms_kRTTI("NiSkinData", &NiObject::ms_RTTI);

// @fnv 0x00a84d20
const NiRTTI* NiSkinData::GetRTTI() const { return &ms_kRTTI; }

// @fnv 0x00a84d30
NiObject* NiSkinData_CreateObject() { return new NiSkinData; }

NiSkinData::NiSkinData() : m_sp(nullptr), m_pBoneData(nullptr) {}

// @fnv 0x00a854c0
NiSkinData::NiSkinData(unsigned count, SkinBoneData* bones, const NiTransform& rootToSkin, NiPoint3* vertices)
    : m_sp(nullptr), m_kSkinTransform(rootToSkin), m_pBoneData(bones), m_uiBoneCount(count)
{
    ComputeBoneBounds(vertices);
}

// @fnv 0x00a84ef0 (scalar deleting destructor)
NiSkinData::~NiSkinData()
{
    FreeBoneVertData();
    g_memoryManager.Deallocate(m_pBoneData);
}

unsigned NiSkinData::GetBoneCount() { return m_uiBoneCount; }

// @fnv 0x00a632e0
void NiStream::SetError(unsigned value) { m_uiLastError = value; }

namespace {
bool HasSkinPartitionLink(unsigned version)
{
    return version >= 0x04000001 && version < 0x0a010065;
}

void CheckSkinVersion(NiStream& stream, unsigned count)
{
    if (stream.m_uiNifFileUserDefinedVersion >= 11 || stream.m_uiLastError || !count ||
        !_stricmp(stream.m_acFileName, "Meshes\\Creatures\\Rat\\mange.NIF"))
        return;
    stream.SetError(3);
    if (!g_NiMessageBox)
        return;
    char message[512];
    const char* author = stream.m_BSStreamHeader.pAuthor;
    std::snprintf(message, sizeof(message), "%s%s%s contains old skin info and needs to be re-exported.",
        author, *author ? ": " : "", stream.m_acFileName);
    g_NiMessageBox(message, "Old Version", 0);
}

template<class T>
T* AllocateSkinArray(unsigned count)
{
    static_assert(std::is_trivially_destructible_v<T>, "Gamebryo frees the entire array as one block");
    if (count > 0xffffffffu / sizeof(T))
        throw std::bad_array_new_length();
    void* memory = g_memoryManager.Allocate(static_cast<unsigned>(count * sizeof(T)));
    if (!memory)
        throw std::bad_alloc();
    return ::new(memory) T[count];
}
}

// @fnv 0x00a84f50
void NiSkinData::LoadBinary(NiStream& stream)
{
    NiObject::LoadBinary(stream);
    m_kSkinTransform.LoadBinary(stream);
    FnvStartup::ReadStreamValue(stream, m_uiBoneCount);
    m_pBoneData = AllocateSkinArray<SkinBoneData>(m_uiBoneCount);
    // All records must be releasable even if the input ends in the first one.
    for (unsigned i = 0; i < m_uiBoneCount; ++i)
    {
        m_pBoneData[i].m_pkVertexWeights = nullptr;
        m_pBoneData[i].m_usVertexWeightCount = 0;
    }
    if (HasSkinPartitionLink(stream.m_uiNifFileVersion))
        stream.ReadLinkID();
    unsigned char hasWeights = 1;
    if (stream.m_uiNifFileVersion >= 0x0401000d)
        FnvStartup::ReadStreamValue(stream, hasWeights);
    CheckSkinVersion(stream, m_uiBoneCount);
    for (unsigned i = 0; i < m_uiBoneCount; ++i)
    {
        auto& bone = m_pBoneData[i];
        bone.m_kSkinToBoneTransform.value.LoadBinary(stream);
        bone.m_kBound.LoadBinary(stream);
        FnvStartup::ReadStreamValue(stream, bone.m_usVertexWeightCount);
        if (!hasWeights)
            continue;
        // A zero length allocation on bone zero still marks the whole skin as weighted.
        bone.m_pkVertexWeights = AllocateSkinArray<SkinBoneVertData>(bone.m_usVertexWeightCount);
        for (unsigned j = 0; j < bone.m_usVertexWeightCount; ++j)
        {
            auto& weight = bone.m_pkVertexWeights[j];
            FnvStartup::ReadStreamValue(stream, weight.m_usBoneIndex);
            FnvStartup::ReadStreamValue(stream, weight.m_fWeight);
        }
    }
    if (stream.m_uiNifFileVersion == 0x04010009)
    {
        unsigned char unused;
        FnvStartup::ReadStreamValue(stream, unused);
    }
}

// @fnv 0x00a84ce0
void NiSkinData::LinkObject(NiStream& stream)
{
    NiObject::LinkObject(stream);
    if (HasSkinPartitionLink(stream.m_uiNifFileVersion))
        m_sp = stream.GetLoadedObject();
}

// PC A84C70 folds to the same forwarding code for unrelated classes.
bool NiSkinData::RegisterStreamables(NiStream& stream)
{
    return NiObject::RegisterStreamables(stream);
}

// @fnv 0x00a85250
void NiSkinData::SaveBinary(NiStream& stream)
{
    NiObject::SaveBinary(stream);
    m_kSkinTransform.SaveBinary(&stream);
    FnvStartup::WriteStreamValue(stream, m_uiBoneCount);
    const unsigned char hasWeights = m_uiBoneCount && m_pBoneData[0].m_pkVertexWeights;
    FnvStartup::WriteStreamValue(stream, hasWeights);
    for (unsigned i = 0; i < m_uiBoneCount; ++i)
    {
        auto& bone = m_pBoneData[i];
        bone.m_kSkinToBoneTransform.value.SaveBinary(&stream);
        bone.m_kBound.SaveBinary(stream);
        FnvStartup::WriteStreamValue(stream, bone.m_usVertexWeightCount);
        if (!hasWeights)
            continue;
        for (unsigned j = 0; j < bone.m_usVertexWeightCount; ++j)
        {
            const auto& weight = bone.m_pkVertexWeights[j];
            FnvStartup::WriteStreamValue(stream, weight.m_usBoneIndex);
            FnvStartup::WriteStreamValue(stream, weight.m_fWeight);
        }
    }
}

// @fnv 0x00a84d70
// pdb: NiSkinData::IsEqual | NiSkinData.obj | retail, object-file gap fill, high
// pdb params: pkObject
// pdb locals: pkSkinData, i, pkBoneData, v, pkBoneVertData
bool NiSkinData::IsEqual(NiObject* object) const
{
    if (!NiObject::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiSkinData*>(object);
    if (m_kSkinTransform != other->m_kSkinTransform || m_uiBoneCount != other->m_uiBoneCount)
        return false;
    return EqualSkinBones(m_pBoneData, other->m_pBoneData, m_uiBoneCount);
}

// Temporary point storage has the same lifetime and growth rule as the PC
// NiTSet<NiPoint3>: reserve once, reset the count for each subsequent bone.
struct NiSkinPoints
{
    NiPoint3* data = nullptr;
    unsigned capacity = 0;
    unsigned size = 0;

    ~NiSkinPoints() { g_memoryManager.Deallocate(data); }
    void Reallocate(unsigned count);
};

// @fnv 0x00a84e70
void NiSkinPoints::Reallocate(unsigned count)
{
    if (count == capacity)
        return;
    NiPoint3* replacement = count ? AllocateSkinArray<NiPoint3>(count) : nullptr;
    if (replacement)
        for (unsigned i = 0; i < size; ++i)
            replacement[i] = data[i];
    g_memoryManager.Deallocate(data);
    data = replacement;
    capacity = count;
}

// @fnv 0x00a853c0
void NiSkinData::ComputeBoneBounds(NiPoint3* vertices)
{
    NiSkinPoints points;
    for (unsigned i = 0; i < m_uiBoneCount; ++i)
    {
        auto& bone = m_pBoneData[i];
        points.size = 0;
        for (unsigned j = 0; j < bone.m_usVertexWeightCount; ++j)
        {
            if (points.size == points.capacity)
                points.Reallocate(points.capacity ? 2 * points.capacity : 1);
            points.data[points.size++] = vertices[bone.m_pkVertexWeights[j].m_usBoneIndex];
        }
        NiBound bound;
        bound.ComputeFromPoints(static_cast<int>(points.size), points.data);
        bound.Update(bound, bone.m_kSkinToBoneTransform.value);
        bone.m_kBound = {bound.m_kCenter.x, bound.m_kCenter.y, bound.m_kCenter.z, bound.m_fRadius};
    }
}
